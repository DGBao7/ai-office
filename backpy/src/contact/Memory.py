import logging
from threading import Lock

from src.hr.Hr import Assistant
from src.utils.Safe import (
    clean ,
    clip ,
    dropInstructionLines ,
    neutralizeTags ,
    newNonce ,
    sanitize ,
    stripLongCode ,
    stripOuterFence ,
)

log = logging.getLogger("memory")


_EMPTY_WORDS = frozenset([
    "none" , "null" , "nil" , "n/a" , "na" , "undefined" , "empty" , "(empty)" , "[]" , "{}" ,
])


class Memory(Assistant):
    def __init__(
        self ,
        provider : list ,
        shortTermTurns : int = 6 ,
        maxLongTermChars : int = 3000 ,
        maxMessageChars : int = 6000 ,
        transcriptMessageChars : int = 1500 ,
        maxPendingTurns : int = 12 ,
        retryCooldown : int = 2
    ):
        super().__init__(provider)

        if not provider:
            raise ValueError("Memory cần ít nhất 1 provider")

        self.manager = provider[0]

        

        if self.employee is self.manager:
            self.employee = None

        self.shortTermTurns = shortTermTurns
        self.maxLongTermChars = maxLongTermChars
        self.maxMessageChars = maxMessageChars
        self.transcriptMessageChars = transcriptMessageChars
        self.maxPendingTurns = maxPendingTurns
        self.retryCooldown = retryCooldown

        self.shortterm_memory = []
        self.longterm_memory = ""
        self.pending = []                  
        self._cooldown = 0               

        self.lock = Lock()                 
        self._updateLock = Lock()          

    

    @staticmethod
    def _asPair(conversation):
        """Trả về (user, mentor) nếu đầu vào đúng dạng, ngược lại trả None."""
        if not isinstance(conversation , (list , tuple)) or len(conversation) != 2:
            return None

        user , mentor = conversation

        if not isinstance(user , str) or not isinstance(mentor , str):
            return None

        return user , mentor

    def updateShortterm(self , conversation : list)->bool:
        pair = self._asPair(conversation)

        if pair is None:
            log.warning("updateShortterm: bỏ qua đầu vào không hợp lệ")
            return False

        user = clip(clean(pair[0]) , self.maxMessageChars)
        mentor = clip(clean(pair[1]) , self.maxMessageChars)

        with self.lock:
            
            self.shortterm_memory.append("user: " + user)
            self.shortterm_memory.append("mentor: " + mentor)

            excess = len(self.shortterm_memory) - 2 * self.shortTermTurns

            if excess > 0:
                excess += excess % 2      
                del self.shortterm_memory[:excess]

        return True

    def returnShortterm(self)->list:
        with self.lock:
            return list(self.shortterm_memory)

    def returnLongterm(self)->str:
        with self.lock:
            return self.longterm_memory

   

    def updateLongterm(
        self ,
        prompt : str ,
        conversation : list = None
    )->bool:
        """Gộp lượt chat mới (và các lượt còn tồn) vào long-term. Trả True nếu đã cập nhật.

        Không bao giờ ném exception vì lỗi model; lỗi chỉ được ghi log và lượt chat
        được giữ lại trong `pending` để thử lại lần sau.
        """
        with self._updateLock:
            pair = self._asPair(conversation) if conversation is not None else None

            with self.lock:
                if pair is not None:
                    self.pending.append(pair)

                dropped = len(self.pending) - self.maxPendingTurns

                if dropped > 0:
                   
                    del self.pending[:dropped]
                    log.warning("memory: bỏ %d lượt chưa tóm tắt (lỗi kéo dài)" , dropped)

                if not self.pending:
                    return False

                if self._cooldown > 0:
                    self._cooldown -= 1
                    return False

                current = self.longterm_memory
                batch = list(self.pending)

           
            nonce = newNonce()
            messages = self._buildMessages(prompt , current , batch , nonce)
            summary = self._summarize(messages)

            with self.lock:
                if summary is None:
                    self._cooldown = self.retryCooldown
                    return False

                self.longterm_memory = summary
                del self.pending[:len(batch)]     
                self._cooldown = 0

            return True

    def hasPending(self)->bool:
        with self.lock:
            return len(self.pending) > 0

   

    def _line(self , role : str , text : str , nonce : str)->str:
        body = clean(text)
        body = stripLongCode(body)
        body = sanitize(body , nonce , self.transcriptMessageChars)

        
        body = body.replace("\n" , "\n    ")

        return f"{role}: {body}"

    def _buildMessages(
        self ,
        prompt : str ,
        current : str ,
        batch : list ,
        nonce : str
    )->list:
        lines = []

        for user , mentor in batch:
            lines.append(self._line("learner" , user , nonce))
            lines.append(self._line("mentor" , mentor , nonce))

        existing = sanitize(current , nonce , self.maxLongTermChars * 2) or "(empty)"
        transcript = "\n".join(lines)

        content = (
            f"<existing_memory_{nonce}>\n{existing}\n</existing_memory_{nonce}>\n\n"
            f"<new_conversation_{nonce}>\n{transcript}\n</new_conversation_{nonce}>"
        )

        return [
            {"role" : "system" , "content" : prompt} ,
            {"role" : "user" , "content" : content} ,
        ]

    def _summarize(self , messages : list):
        """Thử manager rồi employee. Trả về bản tóm tắt đã kiểm tra, hoặc None."""
        for name , agent in (("manager" , self.manager) , ("employee" , self.employee)):
            if agent is None:
                continue

            try:
                raw = agent.chat(messages)
            except Exception as error:
                log.warning("memory %s lỗi: %s: %s" , name , type(error).__name__ , str(error)[:200])
                continue

            summary = self._validate(raw)

            if summary is None:
                log.warning("memory %s trả về bản tóm tắt không dùng được" , name)
                continue

            return summary

        return None

    def _validate(self , raw):
        """Kiểm tra và làm sạch bản tóm tắt. Trả None nếu không dùng được."""
        if not isinstance(raw , str):
            return None                  

        text = clean(raw).strip()
        text = stripOuterFence(text)
        text = neutralizeTags(text)

        text , dropped = dropInstructionLines(text)

        if dropped:
            log.warning("memory: đã loại %d dòng giống mệnh lệnh khỏi bản tóm tắt" , dropped)

       
        while "\n\n\n" in text:
            text = text.replace("\n\n\n" , "\n\n")

        text = text.strip()

        if not text or text.lower().strip(" .!:;,") in _EMPTY_WORDS:
            return None

        if len(text) > self.maxLongTermChars:
            
            cut = text[:self.maxLongTermChars]
            newline = cut.rfind("\n")

            if newline > self.maxLongTermChars // 2:
                cut = cut[:newline]

            text = cut.rstrip()
            log.warning("memory: bản tóm tắt vượt giới hạn %d ký tự, đã cắt" , self.maxLongTermChars)

        return text