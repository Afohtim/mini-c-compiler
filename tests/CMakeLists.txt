include(FetchContent)
FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
        GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(googletest)

add_executable(unit_tests lexer_test.cpp)
target_link_libraries(unit_tests PRIVATE dsl_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(unit_tests PROPERTIES TIMEOUT 10)

add_test(NAME e2e
        COMMAND ${PROJECT_SOURCE_DIR}/scripts/run_e2e.sh $<TARGET_FILE:DSL> ${CMAKE_CURRENT_SOURCE_DIR}/programs)
set_tests_properties(e2e PROPERTIES TIMEOUT 60)