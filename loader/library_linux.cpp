#include <dlfcn.h>
#include "library.hpp"

Library open_library(int index)
{
    const char* paths[] = {"./libimpl1.so", "./libimpl2.so"};
    Library library = dlopen(paths[index], RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        std::cerr << dlerror() << '\n';
    }
    return library;
}

Operation find_operation(Library library, const char* name)
{
    dlerror();
    auto operation = reinterpret_cast<Operation>(dlsym(library, name));
    if (const char* error = dlerror()) {
        std::cerr << error << '\n';
        return nullptr;
    }
    if (!operation) {
        std::cerr << "Invalid function address: " << name << '\n';
    }
    return operation;
}

void close_library(Library library)
{
    dlclose(library);
}

// cd ~/Operation_Systems/lab5
// cmake -S . -B build/linux
// cmake --build build/linux
// cd build/linux

// printf '%s\n' '1 0 0.1' '2 3 4' | ./prog1
// printf '%s\n' '1 0 0.1' '2 3 4' 0 '1 0 0.1' '2 3 4' 0 '2 3 4' | ./prog2