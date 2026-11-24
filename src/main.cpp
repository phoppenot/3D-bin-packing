#include <iostream>

#include "InstanceReader.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: packing_solver <instance_file>\n";
        return 1;
    }

    try {
        Instance instance = readFile(argv[1]);

        printInstance(instance);

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}