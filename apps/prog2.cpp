#include "library.hpp"

static Library load_library(int index, Operation& derivative, Operation& square)
{
    Library handle = open_library(index);
    if (!handle) {
        return nullptr;
    }

    const Operation new_derivative = find_operation(handle, "Derivative");
    const Operation new_square = find_operation(handle, "Square");
    if (!new_derivative || !new_square) {
        close_library(handle);
        return nullptr;
    }

    derivative = new_derivative;
    square = new_square;
    return handle;
}

int main()
{
    int current = 0;
    Operation derivative = nullptr;
    Operation square = nullptr;
    Library handle = load_library(current, derivative, square);
    if (!handle) {
        return 1;
    }

    std::cout.precision(7);
    for (std::string line; std::getline(std::cin, line);) {
        std::istringstream input(line);
        char command;
        if (!(input >> command)) {
            continue;
        }

        if (command == '0') {
            char extra;
            if (input >> extra) {
                std::cout << "Invalid command\n";
                continue;
            }
            int next = 1 - current;
            if (Library new_handle = load_library(next, derivative, square)) {
                close_library(handle);
                handle = new_handle;
                current = next;
                std::cout << "Implementation " << current + 1 << '\n';
            }
        } else {
            execute_command(command, input, derivative, square);
        }
    }

    close_library(handle);
}
