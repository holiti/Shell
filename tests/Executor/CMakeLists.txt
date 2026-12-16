add_executable(executor_tests
    FdUtilityTest.cpp
)

target_link_libraries(executor_tests
    PRIVATE
        executor
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(executor_tests)
