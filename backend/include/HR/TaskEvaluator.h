#ifndef TASKEVALUATOR_H
#define TASKEVALUATOR_H

#include "HR/Hr.h"

#include "utils/Str.h"

#include <string>
#include <memory>
#include <vector>
#include <nlohmann/json.hpp>
#include <exception>
#include <stdexcept>
#include <iostream>

namespace hr
{
    class TaskEvaluator : public Divisions
    {
    public:
        TaskEvaluator(
            std::string name ,
            std::vector<std::unique_ptr<providers::Provider>> &agents
        );  

        std::string run(
            nlohmann::json prompt ,
            std::string input ,
            std::vector<std::string> &memory_short ,
            std::string &memory_long
        );

        std::string backup(
            nlohmann::json prompt ,
            std::string input ,
            std::vector<std::string> &memory ,
            std::string &memory_long
        );
    };
}

#endif