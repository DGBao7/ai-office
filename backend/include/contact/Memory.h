#ifndef MEMORY_H
#define MEMORY_H

#include "HR/Hr.h"

#include "utils/Str.h"

#include <string>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>
#include <iostream>

namespace contact
{
    class Memory
    {
    private:
        std::string name;
        std::vector<std::string> short_term;
        std::string long_term;
        providers::Provider *manager = nullptr;
        providers::Provider *employee = nullptr;

    public:
        Memory(
            std::vector<std::unique_ptr<providers::Provider>> &agents
        );

        Memory();

        void push(
            std::vector<std::string> conversation
        );

        std::vector<std::string> return_short_term();

        std::string return_long_term();

        std::string run(
            nlohmann::json prompt ,
            std::string input
        );

        std::string backup(
            nlohmann::json prompt ,
            std::string input
        );

        void update_longterm(std::string updated_version);
    };
}

#endif