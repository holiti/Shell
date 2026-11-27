cmake_minimum_required(VERSION 3.23)
project(Shell)

include(CTest)
include(cmake/Dependencies.cmake)
include(cmake/Doxygen.cmake)

add_subdirectory(src/Console)
add_subdirectory(tests/Console)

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




