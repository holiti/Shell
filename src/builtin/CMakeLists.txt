add_library(builtin)

set(HEAD_DIR "${CMAKE_SOURCE_DIR}/include/builtin")
set(SRC_DIR "${CMAKE_SOURCE_DIR}/src/builtin")

target_sources(builtin
    PUBLIC
        FILE_SET builtin
        TYPE HEADERS
        BASE_DIRS
            ${HEAD_DIR}
        FILES
            ${HEAD_DIR}/Builtin.h
    PRIVATE
        ${SRC_DIR}/Builtin.cpp
)

target_link_libraries(builtin
    PRIVATE
        spdlog::spdlog
)

target_compile_definitions(builtin PRIVATE
    CHUNI2_CAVE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/zero_miner"
)
