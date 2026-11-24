#include "commands.hpp"
#include "contracts.hpp"

int main()
{
    std::cout.precision(7);
    for (std::string line; std::getline(std::cin, line);) {
        std::istringstream input(line);
        char command;
        if (input >> command) {
            execute_command(command, input, Derivative, Square);
        }
    }
}
