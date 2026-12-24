cmake_minimum_required(VERSION 3.23)
project(Shell)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SHELL_DATA_DIR "$ENV{HOME}/.cache/Shell")
file(MAKE_DIRECTORY "${SHELL_DATA_DIR}")
file(MAKE_DIRECTORY "${SHELL_DATA_DIR}/logs")

include(CTest)
include(cmake/Dependencies.cmake)
include(cmake/Doxygen.cmake)

# Shell
add_subdirectory(src/Shell)
add_subdirectory(tests/Shell)

# Console
add_subdirectory(src/Console)
add_subdirectory(tests/Console)

# Parser
add_subdirectory(src/Parser)
add_subdirectory(tests/Parser)

# Executor
add_subdirectory(src/Executor)
add_subdirectory(tests/Executor)

# Builtin
add_subdirectory(src/builtin)

add_executable(main)
target_sources(main
    PRIVATE
        src/main.cpp
)

target_link_libraries(main
    PRIVATE
        console
        parser
        executor
        shell
        spdlog::spdlog
)

target_compile_definitions(parser PUBLIC
    SHELL_DATA_DIR="${SHELL_DATA_DIR}"
)




