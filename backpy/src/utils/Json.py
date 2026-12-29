import json

class Json:
    def __init__(self):
        self.data = {}
        
    def load(self , path : str)->None:
        with open(path , "r") as file:
            self.data = json.load(file)
            
    def get(self , key : str)->list:
        return self.data[key]