#ifndef MEMORY_H
#define MEMORY_H

#include "HR/Hr.h"

#include <string>
#include <vector>
#include <memory>

namespace contact
{
    class Memory
    {
    private:
        std::string name;
        std::vector<std::string> history;
        providers::Provider *manager = nullptr;
        providers::Provider *employee = nullptr;

    public:
        // Memory(
        //     std::string namei , 
        //     std::vector<std::unique_ptr<providers::Provider>> &agents
        // );

        Memory();

        void push(
            std::vector<std::string> conversation
        );

        std::vector<std::string> return_history();
    };
}

#endif