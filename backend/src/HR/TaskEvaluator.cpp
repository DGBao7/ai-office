#include "HR/TaskEvaluator.h"

namespace hr
{
    TaskEvaluator::TaskEvaluator(
        std::string name ,
        std::vector<std::unique_ptr<providers::Provider>> &agents
    )
        : Divisions(name , agents)
    {
        this -> manager = this -> agents[0].get();
        this -> employee = this -> agents[2].get();
    }

    std::string TaskEvaluator::backup(
        nlohmann::json prompt ,
        std::string input ,
        std::vector<std::string> &memory_short ,
        std::string &memory_long
    )
    {
        nlohmann::json request = prompt;
        request["user_request"] = input;
        request["short_term_memory"] = memory_short;
        request["long_term_memory"] = memory_long;

        std::string question = request.dump();

        std::string output = this -> employee -> _ask(question);

        return output;
    }

    std::string TaskEvaluator::run(
        nlohmann::json prompt ,
        std::string input ,
        std::vector<std::string> &memory_short ,
        std::string &memory_long
    )
    {
        std::string manager_error;

        nlohmann::json request = prompt;
        request["user_request"] = input;
        request["short_term_memory"] = memory_short;
        request["long_term_memory"] = memory_long;

        if (prompt.empty())
        {
            return "hr/task evaluator prompt blank\n";
        }

        std::string question = request.dump();

        try
        {
            std::string output = this -> manager -> _ask(question);

            bool api_error = output.find(" API error:") != std::string::npos;

            if (!utils::_is_blank(output) && !api_error)

            if (!utils::_is_blank(output))
            {
                return output;
            }
        }
        catch (std::exception &error)
        {
            manager_error = "hr/task evaluator " + std::string(error.what());
        }
        catch (...)
        {
            manager_error = "hr/task evaluator manager error\n";
        }

std::cout << "hr/task evaluator manager error\n";
std::cout << manager_error << "\n";
std::cout << "switch to employee\n";

        return this -> backup(
            prompt , 
            input , 
            memory_short ,
            memory_long
        );
    }
}