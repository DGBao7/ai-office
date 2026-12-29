from src.hr.Hr import Assistant

from src.providers.Provider import Provider

from textwrap import dedent
from threading import Lock

class Memory(Assistant):
    def __init__(self, provider : Provider):
        super().__init__(provider)
        self.manager = provider[0]
        self.employee = provider[1]
        self.shortterm_memory = []
        self.longterm_memory = ""
        self.lock = Lock()
        
    def updateShortterm(self , conversation : list)->None:
        if (len(self.shortterm_memory) == 12):
            self.shortterm_memory = self.shortterm_memory[2 : ]
            
        self.shortterm_memory.append("user: " + conversation[0])
        self.shortterm_memory.append("mentor: " + conversation[1])
        
    def updateLongterm(
        self , 
        prompt : str ,
        conversation : list
    )->None:
        content = dedent(f"""
            <existing_memory>
            {self.longterm_memory}
            </existing_memory>

            <new_conversation>
            "user: " {conversation[0]}
            "mentor: " {conversation[1]}
            </new_conversation>
        """).strip()
        
        new_memory = ""
        
        question = [
            {
                "role" : "system" ,
                "content" : prompt
            } ,
            {
                "role" : "user" ,
                "content" : content
            }
        ]
        
        try:
            new_memory = self.manager.chat(question)
        except:
            print("Memory manager error")
            new_memory = self.employee.chat(question)
            
        with self.lock:
            self.longterm_memory = new_memory
        
    def returnShortterm(self):
        return self.shortterm_memory
    
    def returnLongterm(self):
        with self.lock:
            return self.longterm_memory