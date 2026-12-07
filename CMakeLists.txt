cmake_minimum_required(VERSION 3.16)
project(unification_algorithms LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(unification-algorithms
    unification-algorithms/main.cpp
    unification-algorithms/term.cpp
    unification-algorithms/dag.cpp
    unification-algorithms/robinson.cpp
    unification-algorithms/martelli.cpp
    unification-algorithms/paterson.cpp
)
