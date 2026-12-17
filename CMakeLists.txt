cmake_minimum_required(VERSION 4.0)
project(TAIFA_my_fantastic_lexer)

set(CMAKE_CXX_STANDARD 20)

add_executable(TAIFA_my_fantastic_lexer main.cpp
        src/Symbols.h
        src/Token.h
        src/NumberParser.h
        src/Lexer.h
        src/Printer.h
        src/KeywordsConfig.h)
