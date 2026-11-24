CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

.PHONY: all clean
all: build/prog1 build/prog2

build:
	mkdir -p $@

build/libimpl%.so: libraries/impl%.cpp common/contracts.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Icommon -fPIC -shared $< -o $@

build/prog1: apps/prog1.cpp common/commands.hpp common/contracts.hpp build/libimpl1.so
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Icommon $< -o $@ -Lbuild -limpl1 -Wl,-rpath,'$$ORIGIN'

build/prog2: apps/prog2.cpp loader/library_linux.cpp loader/library.hpp common/commands.hpp build/libimpl1.so build/libimpl2.so
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Icommon -Iloader apps/prog2.cpp loader/library_linux.cpp -o $@ -ldl

clean:
	rm -rf build


# cd ~/Operation_Systems/lab5
# git branch --show-current
# make -B
# cd build

# printf '%s\n' '1 0 0.1' '2 3 4' | ./prog1
# printf '%s\n' '1 0 0.1' '2 3 4' 0 '1 0 0.1' '2 3 4' 0 '2 3 4' | ./prog2
