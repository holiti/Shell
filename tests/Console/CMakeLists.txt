add_executable(console_tests
    AutoCompleteTest.cpp
    LineEditTest.cpp
    HistoryTest.cpp
)

target_link_libraries(console_tests
    PRIVATE
        console
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(console_tests)
