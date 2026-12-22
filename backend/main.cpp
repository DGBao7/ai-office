#include "utils/Env.h"
#include "utils/Json.h"

#include "providers/Provider.h"
#include "providers/Initializer.h"

#include "HR/Tutor.h"
#include "prompt/Prompt.h"
#include "contact/Memory.h"

#include <string>
#include <iostream>
#include <vector>
#include <memory>
#include <stdexcept>

#ifdef _WIN32
    #include <windows.h>
#endif

#ifndef MODELS_FILE_PATH
    #define MODELS_FILE_PATH "configs/models.json"
#endif

namespace
{
    std::vector<std::unique_ptr<providers::Provider>> recruit_providers()
    {
        std::unique_ptr<utils::Env> env(utils::_run_env());
        if (!env)
        {
            throw std::runtime_error(
                "Cannot load environment variables. Check the .env file "
                "or provider API-key environment variables."
            );
        }

        utils::Json models(MODELS_FILE_PATH);

        providers::Init initializer;
        initializer._init(*env, "groq", models);
        initializer._init(*env, "openrouter", models);

        auto &configured_providers = initializer._return_models();
        return std::move(configured_providers);
    }

    void append_memory_messages(
        nlohmann::json &messages,
        const std::vector<std::string> &history
    )
    {
        const std::string user_prefix = "user: ";
        const std::string agent_prefix = "agents: ";
        const std::string assistant_prefix = "assistant: ";

        for (const std::string &entry : history)
        {
            if (entry.rfind(user_prefix, 0) == 0)
            {
                messages.push_back({
                    {"role", "user"},
                    {"content", entry.substr(user_prefix.size())}
                });
            }
            else if (entry.rfind(agent_prefix, 0) == 0)
            {
                messages.push_back({
                    {"role", "assistant"},
                    {"content", entry.substr(agent_prefix.size())}
                });
            }
            else if (entry.rfind(assistant_prefix, 0) == 0)
            {
                messages.push_back({
                    {"role", "assistant"},
                    {"content", entry.substr(assistant_prefix.size())}
                });
            }
        }
    }
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    try
    {
        std::vector<std::unique_ptr<providers::Provider>> agents =
            recruit_providers();

        hr::Tutor tutor(agents);
        prompt::Prompt tutor_prompt;
        contact::Memory memory;

        std::cout << "CodeLab Tutor is ready. Type 'exit' to quit.\n\n";

        while (true)
        {
            std::cout << "Question: ";

            std::string input;
            if (!std::getline(std::cin, input))
            {
                break;
            }

            if (input.empty())
            {
                continue;
            }

            if (input == "exit" || input == "quit")
            {
                break;
            }

            // Build the context from previous turns first. The current user
            // message is appended separately, so it is not duplicated.
            nlohmann::json messages = nlohmann::json::array();
            messages.push_back({
                {"role", "system"},
                {"content", tutor_prompt._return_prompt()}
            });

            const std::vector<std::string> history = memory._return_flow();
            append_memory_messages(messages, history);

            messages.push_back({
                {"role", "user"},
                {"content", input}
            });

            const std::string response = tutor._run(messages);
            std::cout << "\nTutor: " << response << "\n\n";

            // Keep the role names supported by the current Memory class.
            // The team can align these names when Memory is refactored.
            memory._save_contact(input, "user");
            memory._save_contact(response, "agents");
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << "Fatal error: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
