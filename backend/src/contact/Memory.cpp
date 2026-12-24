#include "contact/Memory.h"

namespace contact
{
    // Memory::Memory(
    //     std::string namei , 
    //     std::vector<std::unique_ptr<providers::Provider>> &agents
    // ) {
    //     this->name = namei;
    //     this->manager = agents[1].get();
    //     this->employee = agents[2].get();
    // }

    Memory::Memory() {}

    void Memory::push(
        std::vector<std::string> conversation
    ) {
        if (this->history.size() == 12) {
            std::vector<std::string> new_conversation(
                conversation.begin() + 4 ,
                conversation.end()
            );
        }

        this->history.push_back(
            "user: " + conversation[0]
        );

        this->history.push_back(
            "assistant: " + conversation[1]
        );
    }

    std::vector<std::string> Memory::return_history() {
        return this->history;
    }
}