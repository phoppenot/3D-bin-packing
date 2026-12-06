#pragma once

#include <string>

#include "Instance.hpp"


Instance readFile(const std::string& filename);

void printInstance(const Instance& instance);