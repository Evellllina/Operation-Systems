#include <windows.h>
#include "library.hpp"

Library open_library(int index)
{
    const wchar_t* paths[] = {L".\\impl1.dll", L".\\impl2.dll"};
    HMODULE library = LoadLibraryW(paths[index]);
    if (!library) {
        const DWORD error = GetLastError();
        std::cerr << "Cannot load impl" << index + 1 << ".dll (Windows error "
                  << error << ")\n";
    }
    return library;
}

Operation find_operation(Library library, const char* name)
{
    const FARPROC address = GetProcAddress(static_cast<HMODULE>(library), name);
    if (!address) {
        const DWORD error = GetLastError();
        std::cerr << "Cannot find " << name << " (Windows error " << error << ")\n";
    }
    return reinterpret_cast<Operation>(address);
}

void close_library(Library library)
{
    FreeLibrary(static_cast<HMODULE>(library));
}

// cmake -S . -B build/windows -G "Visual Studio 17 2022" -A x64
// cmake --build build/windows --config Release
// cd build/windows/Release

// @('1 0 0.1', '2 3 4') | .\prog1.exe
// @('1 0 0.1', '2 3 4', '0', '1 0 0.1', '2 3 4', '0', '2 3 4') | .\prog2.exe