class Env:
    def __init__(self):
        self.env = dict()
        
    def load(self , path : str)->None:
        file = open(path , "r")
        
        content = file.read()
        content = content.split("\n")
        
        for i in range(len(content)):
            line = content[i].split("=")
            
            self.env[line[0]] = line[1]
        
    def get(self , key : str)->str:
        return self.env[key]
        
    def getAPIs(self)->dict:
        return self.env
    
    