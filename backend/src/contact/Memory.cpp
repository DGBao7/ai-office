#include "contact/Memory.h"

namespace contact
{
    Memory::Memory(
        std::vector<std::unique_ptr<providers::Provider>> &agents
    ) {
        this->manager = agents[0].get();
        this->employee = agents[2].get();
    }

    Memory::Memory() {}

    void Memory::push(
        std::vector<std::string> conversation
    ) {
        if (this->short_term.size() == 12) {
// std::cerr << this->short_term.size() << "=======================================";
            std::vector<std::string> new_shortterm(
                this->short_term.begin() + 4 ,
                this->short_term.end()
            );

            this->short_term = new_shortterm;
        }
// std::cerr << conversation.size() << "???????????????";
        this->short_term.push_back(
            "user: " + conversation[0]
        );

        this->short_term.push_back(
            "assistant: " + conversation[1]
        );
    }

    std::vector<std::string> Memory::return_short_term() {
        return this->short_term;
    }

    std::string Memory::return_long_term() {
        return this->long_term;
    }

    std::string Memory::backup(
        nlohmann::json prompt ,
        std::string input
    ) {
        nlohmann::json request = prompt;
        request["user_request"] = input;
        request["memory"] = this->long_term;

        std::string question = request.dump();
        std::string output = this->employee->_ask(question);

        return output;
    }

    std::string Memory::run(
        nlohmann::json prompt ,
        std::string input
    ) {
        std::string manager_error;

        nlohmann::json request = prompt;
        request["user_request"] = input;
        request["memory"] = this->long_term;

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
            manager_error = "memory error " + std::string(error.what());
        }
        catch (...)
        {
            manager_error = "memory error cant catch\n";
        }

std::cerr << "memory error\n";
std::cerr << manager_error << "\n";
std::cerr << "switch to employee\n";

        return this -> backup(prompt , input);
    }

    void Memory::update_longterm(std::string updated_version) {
        this->long_term = updated_version;
    }
}