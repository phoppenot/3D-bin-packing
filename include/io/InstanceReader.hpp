#pragma once

#include <nlohmann/json.hpp>

#include "Instance.hpp"


Instance readFile(const std::string& filename);

void printInstance(const Instance& instance);