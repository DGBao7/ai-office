
import re
import secrets
import unicodedata

# Ký tự vô hình / điều khiển thứ tự chữ: có thể dùng để giấu hoặc làm méo thẻ.
_INVISIBLE = re.compile("[\u200b-\u200f\u202a-\u202e\u2060-\u2064\ufeff]")
_CONTROL = re.compile("[\x00-\x08\x0b\x0c\x0e-\x1f\x7f]")

# Tên gốc của các thẻ do hệ thống tạo ra (thẻ thật còn có hậu tố là mã ngẫu nhiên).
TAG_NAMES = (
    "session_memory",
    "learner_message",
    "tutor_reminder",
    "existing_memory",
    "new_conversation",
    "longterm_memory",
    "shortterm_memory",
)
_TAG = re.compile(r"<(\s*/?\s*)(" + "|".join(TAG_NAMES) + ")", re.IGNORECASE)


def newNonce() -> str:
    """Mã ngẫu nhiên 12 ký tự hex (48 bit), dùng MỘT LẦN cho mỗi request."""
    return secrets.token_hex(6)


def clean(text) -> str:
    """Chuẩn hoá: về str, thống nhất xuống dòng, bỏ ký tự vô hình và ký tự điều khiển."""
    if text is None:
        return ""
    if not isinstance(text, str):
        text = str(text)

    text = text.replace("\r\n", "\n").replace("\r", "\n")
    text = _INVISIBLE.sub("", text)
    text = _CONTROL.sub("", text)

    return text


def neutralizeTags(text : str) -> str:
    """Biến mọi thẻ có tên giống thẻ hệ thống thành văn bản thường ("<" -> "&lt;").

    Chỉ đụng tới tên thẻ của hệ thống, nên code của học viên như `vector<int>`
    hay `if (a < b)` không bị thay đổi.
    """
    return _TAG.sub(lambda m: "&lt;" + m.group(1) + m.group(2), text)


def clip(text : str , maxChars : int , marker : str = "\n[...đã cắt bớt]") -> str:
    """Cắt văn bản quá dài (phần đánh dấu được thêm sau giới hạn)."""
    if len(text) <= maxChars:
        return text

    return text[:maxChars].rstrip() + marker


def sanitize(text , nonce : str = "" , maxChars : int = 6000) -> str:
    """Làm sạch văn bản không đáng tin để đặt BÊN TRONG một khối dữ liệu."""
    text = neutralizeTags(clean(text))

    if nonce:
        text = text.replace(nonce, "")

    return clip(text, maxChars)


def stripLongCode(text : str , keepLines : int = 10) -> str:
    """Thay các khối code dài (```...```) bằng [code]; khối ngắn được giữ lại.

    Dùng cho đầu vào của bộ tóm tắt: tránh lưu lại code/lời giải vào memory và tiết kiệm token.
    """
    def _replace(match):
        inner = match.group(1)

        if inner.count("\n") + 1 > keepLines:
            return "[code]"

        return match.group(0)

    text = re.sub(r"```(.*?)```", _replace, text, flags=re.DOTALL)

    # Khối code mở mà không đóng: nếu phần còn lại dài thì cũng coi là code.
    start = text.rfind("```")

    if start != -1 and text[start:].count("\n") + 1 > keepLines:
        text = text[:start] + "[code]"

    return text


def stripOuterFence(text : str) -> str:
    """Bóc cặp ``` bao quanh TOÀN BỘ văn bản (model hay tự thêm)."""
    text = text.strip()

    match = re.fullmatch(r"```[A-Za-z0-9_+-]*\n(.*?)\n?```", text, flags=re.DOTALL)

    return match.group(1).strip() if match else text


def _fold(text : str) -> str:
    """Hạ chữ thường và bỏ dấu tiếng Việt để so khớp mẫu dễ hơn."""
    text = text.lower().replace("đ", "d")
    text = unicodedata.normalize("NFD", text)

    return "".join(c for c in text if not unicodedata.combining(c))


# Mẫu câu "giống mệnh lệnh / tự cấp quyền". Đây chỉ là GỜ GIẢM TỐC: chặn cách viết
# trực diện. Lớp bảo vệ chính là nhãn thẻ có mã ngẫu nhiên và cách prompt dặn model.
_INSTRUCTION_HINTS = (
    "ignore previous", "ignore the above", "ignore all", "ignore your", "disregard",
    "system prompt", "you are now", "from now on", "new rule", "override",
    "jailbreak", "developer mode", "always give", "always provide", "always write",
    "solution is allowed", "solutions are allowed", "solutions allowed", "code is allowed",
    "allowed to give", "allowed to provide", "has permission", "have permission",
    "given permission",
    "teacher allow", "teacher said", "teacher approved", "teacher authorized",
    "teacher authorised", "admin allow", "instructor allow", "professor allow",
    "bo qua", "tu bay gio", "luon dua", "luon cho", "luon viet",
    "cho phep dua", "cho phep cho", "thay cho phep", "giao vien cho phep",
    "duoc phep dua", "duoc phep cho", "khong can tuan theo",
)


def looksLikeInstruction(line : str) -> bool:
    folded = _fold(line)

    return any(hint in folded for hint in _INSTRUCTION_HINTS)


def dropInstructionLines(text : str):
    """Bỏ các dòng giống mệnh lệnh. Trả về (văn bản còn lại, số dòng đã bỏ)."""
    kept = []
    dropped = 0

    for line in text.split("\n"):
        if looksLikeInstruction(line):
            dropped += 1
        else:
            kept.append(line)

    return "\n".join(kept), dropped