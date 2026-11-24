#ifndef LIBRARY_HPP
#define LIBRARY_HPP

#include "commands.hpp"

using Library = void*;

Library open_library(int index);
Operation find_operation(Library library, const char* name);
void close_library(Library library);

#endif
