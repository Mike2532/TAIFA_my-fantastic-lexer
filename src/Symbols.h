#pragma once

#include <string>

class Symbols
{
public:
    static constexpr char Plus() { return '+'; }
    static constexpr char Minus() { return '-'; }
    static constexpr char Asterisk() { return '*'; }
    static constexpr char Slash() { return '/'; }

    static constexpr char Assign() { return '='; }
    static constexpr char Less() { return '<'; }
    static constexpr char Greater() { return '>'; }
    static constexpr char Bang() { return '!'; }
    static constexpr char Ampersand() { return '&'; }
    static constexpr char Pipe() { return '|'; }
    static constexpr char Percent() { return '%'; }
    static constexpr char Caret() { return '^'; }
    static constexpr char Tilde() { return '~'; }

    static constexpr char Comma() { return ','; }
    static constexpr char Dot() { return '.'; }
    static constexpr char Colon() { return ':'; }
    static constexpr char Semicolon() { return ';'; }
    static constexpr char OpenParen() { return '('; }
    static constexpr char CloseParen() { return ')'; }
    static constexpr char LeftBrace() { return '{'; }
    static constexpr char RightBrace() { return '}'; }
    static constexpr char LeftBracket() { return '['; }
    static constexpr char RightBracket() { return ']'; }

    static constexpr char Quote() { return '"'; }
    static constexpr char Backslash() { return '\\'; }
    static constexpr char Underscore() { return '_'; }
    static constexpr char Space() { return ' '; }

    static constexpr char Zero() { return '0'; }
    static constexpr char One() { return '1'; }

    static constexpr char BinMarker() { return 'b'; }
    static constexpr char OctMarker() { return 'o'; }
    static constexpr char HexMarker() { return 'x'; }

    static constexpr char ExponentLower() { return 'e'; }
    static constexpr char ExponentUpper() { return 'E'; }

    static std::string OpenComment() {
        return std::string{Slash(), Asterisk()};
    }

    static std::string CloseComment() {
        return std::string{Asterisk(), Slash()};
    }

    static std::string ExponentOp() {
        return std::string{Asterisk(), Asterisk()};
    }
};