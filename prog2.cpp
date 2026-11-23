#include <dlfcn.h>
#include "commands.hpp"

static void* load_library(const char* path, Operation& derivative, Operation& square)
{
    void* handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        std::cerr << dlerror() << '\n';
        return nullptr;
    }

    dlerror();
    auto new_derivative = reinterpret_cast<Operation>(dlsym(handle, "Derivative"));
    const char* error = dlerror();
    if (!error) {
        auto new_square = reinterpret_cast<Operation>(dlsym(handle, "Square"));
        error = dlerror();
        if (!error && new_derivative && new_square) {
            derivative = new_derivative;
            square = new_square;
            return handle;
        }
    }

    std::cerr << (error ? error : "Invalid function address") << '\n';
    dlclose(handle);
    return nullptr;
}

int main()
{
    const char* libraries[] = {"./libimpl1.so", "./libimpl2.so"};
    int current = 0;
    Operation derivative = nullptr;
    Operation square = nullptr;
    void* handle = load_library(libraries[current], derivative, square);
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
            if (void* new_handle = load_library(libraries[next], derivative, square)) {
                dlclose(handle);
                handle = new_handle;
                current = next;
                std::cout << "Implementation " << current + 1 << '\n';
            }
        } else {
            execute_command(command, input, derivative, square);
        }
    }

    dlclose(handle);
}
