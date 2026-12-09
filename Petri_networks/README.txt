####

This directory contains the solution of the petri networks labwork.

petri*.hpp and petri*.cpp file are the library for petri networks.

each of the test-*.cpp files is a testing program (it has a main function). To actually execute it, compile and run. This is how this can be done for test-001-pools.cpp

g++ -o test -I. -std=c++20 petri*.cpp test-001-pools.cpp
./test

!!! Warning, when compiling tests for philosophers, you need to add the philosopher.cpp file where some functions related to philosophers are implemented.


g++ -o test -I. -std=c++20 petri*.cpp philosophers.cpp test-004-001-philosophers.cpp
./test
