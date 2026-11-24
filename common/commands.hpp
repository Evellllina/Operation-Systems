#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

using Operation = float (*)(float, float);

inline void execute_command(char command, std::istringstream& arguments,
                            Operation derivative, Operation square)
{
    float first, second;
    char extra;
    if (!(arguments >> first >> second) || (arguments >> extra) ||
        !std::isfinite(first) || !std::isfinite(second)) {
        std::cout << "Invalid command\n";
    } else if (command == '1' && second != 0.0f) {
        std::cout << derivative(first, second) << '\n';
    } else if (command == '2' && first > 0.0f && second > 0.0f) {
        std::cout << square(first, second) << '\n';
    } else {
        std::cout << "Invalid command or arguments\n";
    }
}

#endif
