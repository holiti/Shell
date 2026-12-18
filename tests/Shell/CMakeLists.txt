add_executable(shell_tests
    HistoryTest.cpp
)

target_link_libraries(shell_tests
    PRIVATE
        shell
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(shell_tests)
