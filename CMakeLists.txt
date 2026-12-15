cmake_minimum_required(VERSION 3.23)
project(Shell)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
include(cmake/Dependencies.cmake)
include(cmake/Doxygen.cmake)

# Console
add_subdirectory(src/Console)
add_subdirectory(tests/Console)

# Parser
add_subdirectory(src/Parser)
add_subdirectory(tests/Parser)

# Executor
# add_subdirectory(src/Executor)

add_executable(main)
target_sources(main
    PRIVATE
        src/main.cpp
)

target_link_libraries(main
    PRIVATE
        console
        spdlog::spdlog
)




