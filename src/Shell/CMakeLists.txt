add_library(shell)

set(HEAD_DIR "${CMAKE_SOURCE_DIR}/include/Shell")
set(SRC_DIR "${CMAKE_SOURCE_DIR}/src/Shell")

target_sources(shell
    PUBLIC
        FILE_SET shell
        TYPE HEADERS
        BASE_DIRS
            ${HEAD_DIR}
        FILES
            ${HEAD_DIR}/Shell.h
            ${HEAD_DIR}/Terminal.h
            ${HEAD_DIR}/History.h
            ${HEAD_DIR}/JobManager.h
            ${HEAD_DIR}/SignalManager.h
    PRIVATE
        ${SRC_DIR}/Shell.cpp
        ${SRC_DIR}/Terminal.cpp
        ${SRC_DIR}/History.cpp
        ${SRC_DIR}/JobManager.cpp
        ${SRC_DIR}/SignalManager.cpp
)

target_link_libraries(shell
    PUBLIC
        console
        executor
        parser
    PRIVATE
        spdlog::spdlog
)
