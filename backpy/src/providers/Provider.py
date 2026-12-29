from src.utils.Env import Env

from abc import ABC , abstractmethod
import json

class Provider(ABC):
    def __init__(
        self ,
        env : Env ,
        key : str ,
        model : str
    ):
        self.api_key = env.get(key)
        self.model = model
        
    @abstractmethod
    def chat(self , question : list)->str:
        pass