cmake_minimum_required(VERSION 4.4)
project(DSL)

set(CMAKE_CXX_STANDARD 20)

add_executable(DSL main.cpp
        lexer.cpp
        lexer.h
        parser.h
        parser.cpp
        sema.cpp
        sema.h
        codegen.cpp
        codegen.h)
