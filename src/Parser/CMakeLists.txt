add_library(parser)

set(HEAD_DIR "${CMAKE_SOURCE_DIR}/include/Parser")
set(SRC_DIR "${CMAKE_SOURCE_DIR}/src/Parser")

target_sources(parser
    PUBLIC
        FILE_SET parser
        TYPE HEADERS
        BASE_DIRS
            ${HEAD_DIR}
        FILES
            ${HEAD_DIR}/Tokenizer.h
            ${HEAD_DIR}/AST.h
            ${HEAD_DIR}/ArgParser.h
    PRIVATE
        ${SRC_DIR}/Tokenizer.cpp
        ${SRC_DIR}/AST.cpp
        ${SRC_DIR}/ArgParser.cpp
)

target_link_libraries(parser
    PRIVATE
        spdlog::spdlog
)
