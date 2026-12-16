add_library(executor)

set(HEAD_DIR "${CMAKE_SOURCE_DIR}/include/Executor")
set(SRC_DIR "${CMAKE_SOURCE_DIR}/src/Executor")

target_sources(executor
    PUBLIC
        FILE_SET executor
        TYPE HEADERS
        BASE_DIRS
            ${HEAD_DIR}
        FILES
            #${HEAD_DIR}/Executor.h
            ${HEAD_DIR}/FdUtility.h
    PRIVATE
        #${SRC_DIR}/Executor.cpp
        ${SRC_DIR}/FdUtility.cpp
)

target_link_libraries(executor
    PUBLIC
        parser
    PRIVATE
        spdlog::spdlog
)
