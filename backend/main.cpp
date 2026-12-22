#include "utils/Env.h"
#include "utils/Json.h"

#include "providers/GroqProvider.h"
#include "providers/OpenRouterProvider.h"
#include "providers/Provider.h"
#include "providers/Initializer.h"

#include "HR/Hr.h"
#include "HR/SoftwareArchitect.h"
#include "HR/SoftwareEngineer.h"
#include "HR/QaEngineer.h"
#include "HR/TaskEvaluator.h"

#include "prompt/Prompt.h"

#include "server/HttpServer.h"

#include "contact/Memory.h"

#include <string>
#include <iostream>
#include <vector>
#include <memory>
#include <mutex>

#ifdef _WIN32
    #include <windows.h>
#endif

// env
utils::Env *_run_env()
{
    utils::Env *env = utils::_run_env();

    return env;
}

std::vector<std::unique_ptr<providers::Provider>> _recruit()
{
    utils::Env *env = _run_env();

    // utils::Json *models = new utils::Json(MODELS_FILE_PATH);
    utils::Json *models = new utils::Json("models.json");

    providers::Init init;
    init._init(*env , "groq" , *models);
    init._init(*env , "openrouter" , *models);

    std::vector<std::unique_ptr<providers::Provider>> &agents =
        init._return_models();

    return std::move(agents);
}

int main()
{
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    #endif

    std::vector<std::unique_ptr<providers::Provider>> agents =
        _recruit();

    hr::SoftwareEngineer *software_engineer =
        new hr::SoftwareEngineer(
            "software engineer" ,
            agents
        );

    hr::SoftwareArchitect *software_architect =
        new hr::SoftwareArchitect(
            "software architect" ,
            agents
        );

    hr::QaEngineer *qa_engineer =
        new hr::QaEngineer(
            "qa engineer" ,
            agents
        );

    hr::TaskEvaluator *task_evaluator = 
        new hr::TaskEvaluator(
            "task evaluator" ,
            agents
        );

    prompt::Prompt *prompt = new prompt::Prompt();

    contact::Memory *memory = new contact::Memory();

    // std::mutex chat_mutex;

//     server::ChatHandler chat_handler = [&] (const std::string &input) -> std::string
//     {
//         std::lock_guard<std::mutex> lock(chat_mutex);

//         memory -> _save_contact(input , "user");

//         prompt -> _get_user_input(input);

//         std::vector<std::string> memory_flow = memory -> _return_flow();

// std::cerr << "[CHAT] Request received\n";

//         nlohmann::json agent_prompt = prompt -> _return_prompt("task evaluator");

// std::cerr << "[CHAT] Calling TaskEvaluator\n";

//         std::string task_evaluator_response =
//             task_evaluator -> _run(
//                 agent_prompt ,
//                 input , 
//                 memory_flow
//             );  

// std::cerr << "[CHAT] TaskEvaluator finished\n";
// std::cerr << "[CHAT] Response length: "
// << task_evaluator_response.size() << "\n";

//         nlohmann::json evaluation;

//         try
//         {
//             evaluation = nlohmann::json::parse(task_evaluator_response);

//             if (!evaluation.is_object() ||
//                 !evaluation.contains("difficulty_score") ||
//                 !evaluation["difficulty_score"].is_number_integer() ||
//                 !evaluation.contains("result") ||
//                 !evaluation["result"].is_string())
//             {
//                 return "Task evaluation not json or dont have difficulty score.";
//             }
//         }
//         catch (const std::exception &error)
//         {
//             std::cerr << "TaskEvaluator JSON error: "
//                     << error.what() << "\n";

//             std::cerr << "Raw response: "
//                     << task_evaluator_response << "\n";

//             return "Unable to evaluate the task.";
//         }

//         int difficulty_score =
//             evaluation["difficulty_score"].get<int>();

// std::cerr << "[CHAT] JSON parsed successfully\n";
// std::cerr << "[INPUT]: ";
// for (size_t i = 0; i < input.size(); i ++)
// {
//     if (input[i] != '\n')
//     {
//         std::cerr << input[i];
//     }
//     else 
//     {
//         std::cerr << "\n";
//         break;
//     }
// }
// std::cerr << "[CHAT] Difficulty: "
// << difficulty_score << "\n";


//         if (difficulty_score <= 75)
//         {
// std::cerr << "[CHAT] Simple task\n";

//             std::string result =
//                 evaluation["result"].get<std::string>();

//             memory -> _save_contact(result , "assistant");

//             return result;
//         }
//         else
//         {
// std::cerr << "[CHAT] Complex task\n";

//             agent_prompt = prompt -> _return_prompt("software architect");

//             std::string architect_response =
//                 software_architect -> _run(
//                     agent_prompt ,
//                     input ,
//                     memory_flow
//                 );

//             agent_prompt = prompt -> _return_prompt("software engineer");

//             std::string engineer_response =
//                 software_engineer -> _run(
//                     agent_prompt ,
//                     architect_response ,
//                     memory_flow
//                 );

//             agent_prompt = prompt -> _return_prompt("qa engineer");

//             std::string qa_response =
//                 qa_engineer -> _run(
//                     agent_prompt ,
//                     engineer_response ,
//                     memory_flow
//                 );

//             memory -> _save_contact(qa_response , "assistant");

//             return qa_response;
//         }
//     };

    // server::_start(chat_handler);

    // =====================================================================
    while (true) {
        std::cerr << "Question: ";
        std::string input;
        std::getline(std::cin , input);
            
        memory->_save_contact(input , "user");

        prompt->_get_user_input(input);

        std::vector<std::string> memory_flow = memory->_return_flow();

        nlohmann::json agent_prompt = prompt->_return_prompt("task evaluator");

        std::string task_evaluator_response = 
            task_evaluator->_run(
                agent_prompt ,
                input ,
                memory_flow
            );

        nlohmann::json evaluation;

        try {
            if (
                task_evaluator_response.substr(0 , 7) == "```json"
            ) {
                task_evaluator_response =
                    task_evaluator_response.substr(7 , task_evaluator_response.size());
            }

            evaluation = nlohmann::json::parse(task_evaluator_response);

            if (
                !evaluation.is_object() ||
                !evaluation.contains("difficulty_score") ||
                !evaluation["difficulty_score"].is_number_integer() ||
                !evaluation.contains("result") ||
                !evaluation["result"].is_string()
            ) {
                std::cerr << "Task evaluation not json or dont have difficulty score.";
                std::cin.ignore();
                return 1;
            }
        } catch (std::exception &error) {
            std::cerr << "TaskEvaluator JSON error: "
                    << error.what() << "\n";

            std::cerr << "Raw response: "
                    << task_evaluator_response << "\n";

            std::cin.ignore();

            return 1;
        }

        int difficulty_score =
            evaluation["difficulty_score"].get<int>();

        std::string result;

        if (difficulty_score <= 75) {
            result = evaluation["result"].get<std::string>();

            memory->_save_contact(result , "assistant");
        } else {
            agent_prompt = prompt -> _return_prompt("software architect");

            std::string architect_response =
                software_architect -> _run(
                    agent_prompt ,
                    input ,
                    memory_flow
                );

            agent_prompt = prompt -> _return_prompt("software engineer");

            std::string engineer_response =
                software_engineer -> _run(
                    agent_prompt ,
                    architect_response ,
                    memory_flow
                );

            agent_prompt = prompt -> _return_prompt("qa engineer");

            std::string qa_response =
                qa_engineer -> _run(
                    agent_prompt ,
                    engineer_response ,
                    memory_flow
                );

            memory -> _save_contact(qa_response , "assistant");

            result = qa_response;
        }

        std::cerr << result << "\n";
    }

    delete memory;
    delete prompt;
    delete qa_engineer;
    delete software_architect;
    delete software_engineer;
}