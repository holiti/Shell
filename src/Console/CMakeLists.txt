add_library(console)

set(HEAD_DIR "${CMAKE_SOURCE_DIR}/include/Console")
set(SRC_DIR "${CMAKE_SOURCE_DIR}/src/Console")

target_sources(console
    PUBLIC
        FILE_SET console
        TYPE HEADERS
        BASE_DIRS
            ${HEAD_DIR}
        FILES
            ${HEAD_DIR}/History.h
            ${HEAD_DIR}/Console.h
            ${HEAD_DIR}/LineEdit.h
            ${HEAD_DIR}/Terminal.h
            ${HEAD_DIR}/AutoComplete.h
    PRIVATE
        ${SRC_DIR}/History.cpp
        ${SRC_DIR}/Console.cpp
        ${SRC_DIR}/LineEdit.cpp
        ${SRC_DIR}/Terminal.cpp
        ${SRC_DIR}/AutoComplete.cpp

)
target_link_libraries(console
    PRIVATE
        spdlog::spdlog
)
