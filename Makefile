CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

.PHONY: all clean
all: build/prog1 build/prog2

build:
	mkdir -p $@

build/libimpl%.so: impl%.cpp contracts.hpp | build
	$(CXX) $(CXXFLAGS) -fPIC -shared $< -o $@

build/prog1: prog1.cpp commands.hpp contracts.hpp build/libimpl1.so
	$(CXX) $(CXXFLAGS) $< -o $@ -Lbuild -limpl1 -Wl,-rpath,'$$ORIGIN'

build/prog2: prog2.cpp commands.hpp build/libimpl1.so build/libimpl2.so
	$(CXX) $(CXXFLAGS) $< -o $@ -ldl

clean:
	rm -rf build


// cd ~/Operation_Systems/lab5
// git branch --show-current
// make -B
// cd build

// printf '%s\n' '1 0 0.1' '2 3 4' | ./prog1
// printf '%s\n' '1 0 0.1' '2 3 4' 0 '1 0 0.1' '2 3 4' 0 '2 3 4' | ./prog2