#pragma once

#include <iomanip>
#include <iostream>
#include <string>

#include "Token.h"

inline std::string TokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::IDENTIFIER: return "IDENTIFIER";
        case TokenType::KEYWORD: return "KEYWORD";
        case TokenType::INTEGER: return "INTEGER";
        case TokenType::FLOAT: return "FLOAT";
        case TokenType::BINARY: return "BINARY";
        case TokenType::OCTAL: return "OCTAL";
        case TokenType::HEXADECIMAL: return "HEXADECIMAL";
        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::EXPONENT: return "EXPONENT";
        case TokenType::MULTIPLY: return "MULTIPLY";
        case TokenType::DIVIDE: return "DIVIDE";
        case TokenType::SINGLELINECOMMENT: return "SINGLELINECOMMENT";
        case TokenType::OPENMULTILINECOMMENT: return "OPENMULTILINECOMMENT";
        case TokenType::CLOSEMULTILINECOMMENT: return "CLOSEMULTILINECOMMENT";
        case TokenType::COMMA: return "COMMA";
        case TokenType::DOT: return "DOT";
        case TokenType::COLON: return "COLON";
        case TokenType::SEMICOLON: return "SEMICOLON";
        case TokenType::OPENPARENTHESIS: return "OPENPARENTHESIS";
        case TokenType::CLOSEPARENTHESIS: return "CLOSEPARENTHESIS";
        case TokenType::LEFTBRACE: return "LEFTBRACE";
        case TokenType::RIGHTBRACE: return "RIGHTBRACE";
        case TokenType::LEFTBRACKET: return "LEFTBRACKET";
        case TokenType::RIGHTBRACKET: return "RIGHTBRACKET";
        case TokenType::OPERATOR: return "OPERATOR";
        case TokenType::STRING: return "STRING";
        case TokenType::ERROR: return "ERROR";
    }
    return "UNKNOWN";
}

inline void PrintTokens(const TokenList& tokens) {
    if (tokens.empty()) {
        std::cout << "No tokens found.\n";
        return;
    }

    std::cout << std::left
              << std::setw(6)  << "LINE"
              << std::setw(6)  << "COL"
              << std::setw(22) << "TYPE"
              << "VALUE\n"
              << std::string(70, '-') << '\n';

    for (const auto& token : tokens) {
        std::cout << std::left
                  << std::setw(6)  << token.GetLine()
                  << std::setw(6)  << token.GetColumn()
                  << std::setw(22) << TokenTypeToString(token.GetType())
                  << '\'' << token.GetValue() << '\''
                  << '\n';
    }

    std::cout << std::string(70, '-') << '\n';
    std::cout << "Total tokens: " << tokens.size() << '\n';
}