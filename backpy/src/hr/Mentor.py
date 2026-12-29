from src.hr.Hr import Assistant

from src.providers.Provider import Provider

from src.utils.Json import Json

from textwrap import dedent

class Mentor(Assistant):
    def __init__(self, provider):
        super().__init__(provider)
        self.manager = provider[0]
        self.employee = provider[2]
        
    def run(
        self , 
        prompt : str ,
        user : str ,
        longterm_memory : str ,
        shortterm_memory : list
    )->str:
        content = dedent(f"""
            <longterm_memory>
            {longterm_memory}
            </longterm_memory>
            
            <shortterm_memory>
            {shortterm_memory}
            </shortterm_memory>

            <new_conversation>
            {user}
            </new_conversation>
        """).strip()
        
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
            return self.manager.chat(question)
        except:
            print("Mentor manager error")
            return self.employee.chat(question)