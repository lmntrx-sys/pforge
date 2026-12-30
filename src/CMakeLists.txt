cmake_minimum_required(VERSION 3.28)
project(pforge C)

set(CMAKE_C_STANDARD 17)

include(CTest)

add_executable(pforge main.c
        Token.c
        ref_table.c
        lexer.c
        lexer.h
        ref_table.h
        Token.h
        common.h
        memory.h
        memory.c
        parser.h
        parser.c)

if(BUILD_TESTING)
    add_executable(memory_test ../test/memory_test.c memory.c)
    target_include_directories(memory_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME memory_test COMMAND memory_test)
endif()
