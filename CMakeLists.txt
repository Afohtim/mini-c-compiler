cmake_minimum_required(VERSION 3.28)
project(DSL LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(dsl_core STATIC lexer.cpp parser.cpp sema.cpp codegen.cpp)
target_include_directories(dsl_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(dsl_core PRIVATE -Wall -Wextra -Wpedantic -Werror=return-type)

add_executable(DSL main.cpp)
target_link_libraries(DSL PRIVATE dsl_core)
target_compile_options(DSL PRIVATE -Wall -Wextra -Wpedantic -Werror=return-type)

enable_testing()
add_subdirectory(tests)
