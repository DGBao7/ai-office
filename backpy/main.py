from src.utils.Env import Env
from src.utils.Json import Json

from src.providers.GroqProvider import GroqProvider
from src.providers.OpenRouterProvider import OpenRouterProvider

from src.hr.Mentor import Mentor

from src.prompt.Prompt import Prompt

from src.contact.Memory import Memory

from threading import Thread
from queue import Queue

def getModels(json : Json)->list:
    providers = []
    models = []
    
    for provider in json.data:
        providers.append(json.data[provider]["models"])
        
    for i in range(len(providers)):
        for j in range(len(providers[i])):
            models.append(providers[i][j])
            
    return models
        
def getAgents(
        env : Env ,
        json : Json ,
        models : list
    )->list:
    agents = []
    
    for i in range(5):
        if (i < 3):
            agents.append(
                GroqProvider(env , "GROQ_API_KEY" , models[i])
            )
        else:
            agents.append(
                OpenRouterProvider(env , "OPENROUTER_API_KEY" , models[i])
            )
            
    return agents
       
def updateMemory(
    memory : Memory ,
    prompt : Prompt ,
    conversation : list
)->None:
    memory.updateLongterm(prompt , conversation)

def memoryWorker(
    memory : Memory ,
    prompt : str ,
    task : Queue
)->None:
    while (True):
        conversation = task.get()
        
        try:
            if (conversation is None):
                break
            
            memory.updateLongterm(
                prompt ,
                list(conversation)
            )
        except Exception as error:
            print(f"Memory worker error: {error}")
        finally:
            task.task_done()
            
def main():
    env = Env()
    env.load("config/.env")
    
    json = Json()
    json.load("config/models.json")
    
    models = getModels(json)
        
    agents = getAgents(env , json , models)
    
    prompt = Prompt()
    
    mentor = Mentor(agents)
    memory = Memory(agents)
    mentor_prompt = prompt.returnPrompt("mentor")
    memory_prompt = prompt.returnPrompt("memory")
    
    memory_task = Queue()
    memory_thread = Thread(
        target=memoryWorker ,
        args=(memory , memory_prompt , memory_task)
    )
    memory_thread.start()
    try:
        while (True):
            print("==================================")
            user = input("Question: ")
            
            assistant = mentor.run(
                mentor_prompt , 
                user ,
                memory.returnLongterm() ,
                memory.returnShortterm()
            )
            
            print(assistant)
            
            conversation = [user , assistant]
            memory.updateShortterm(conversation)
            memory_task.put(conversation.copy())
    except:
        pass
    finally:
        memory_task.join()

        memory_task.put(None)

        memory_task.join()
        memory_thread.join()

if __name__ == '__main__':
    main()
    