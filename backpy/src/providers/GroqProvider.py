from src.providers.Provider import Provider

from src.utils.Env import Env

from openai import OpenAI
import json

class GroqProvider(Provider):
    def __init__(
        self, 
        env : Env, 
        key : str, 
        model : str
    ):
        super().__init__(env, key, model)
        self.client = OpenAI(
            api_key=self.api_key ,
            base_url="https://api.groq.com/openai/v1"
        )
        
    def chat(self , question : list)->str:
        response = self.client.chat.completions.create(
            model=self.model ,
            messages=question
        )
        
        return response.choices[0].message.content