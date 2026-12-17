#pragma once

#include <algorithm>
#include <string>
#include <vector>

enum class TokenType{
    IDENTIFIER,
    KEYWORD,

    INTEGER,
    FLOAT,
    BINARY,
    OCTAL,
    HEXADECIMAL,

    PLUS,
    MINUS,
    EXPONENT,
    MULTIPLY,
    DIVIDE,
    SINGLELINECOMMENT,
    OPENMULTILINECOMMENT,
    CLOSEMULTILINECOMMENT,

    COMMA,
    DOT,
    COLON,
    SEMICOLON,
    OPENPARENTHESIS,
    CLOSEPARENTHESIS,
    LEFTBRACE,
    RIGHTBRACE,
    LEFTBRACKET,
    RIGHTBRACKET,

    OPERATOR,
    STRING,
    ERROR,
};

class Token
{
public:
    Token(size_t line, size_t column, TokenType type, std::string value)
        : m_line(line), m_column(column), m_type(type), m_value(std::move(value))
    {
    }

    [[nodiscard]] size_t GetLine() const {
        return m_line;
    }

    [[nodiscard]] size_t GetColumn() const {
        return m_column;
    }

    [[nodiscard]] TokenType GetType() const {
        return m_type;
    }

    [[nodiscard]] const std::string& GetValue() const {
        return m_value;
    }

private:
    size_t m_line;
    size_t m_column;
    TokenType m_type;
    std::string m_value;
};

class WordInfo
{
public:
    WordInfo(std::string word, size_t position)
        : m_word(std::move(word)), m_position(position)
    {
    }

    [[nodiscard]] const std::string& GetWord() const {
        return m_word;
    }

    [[nodiscard]] size_t GetPosition() const {
        return m_position;
    }

    [[nodiscard]] bool IsEmpty() const {
        return m_word.empty();
    }

    void RemoveFromBegin(const size_t len) {
        const size_t actual = std::min(len, m_word.size());
        m_word.erase(0, actual);
        m_position += actual;
    }

    void Clear() {
        m_position += m_word.size();
        m_word.clear();
    }

private:
    std::string m_word;
    size_t m_position;
};

using WordInfoList = std::vector<WordInfo>;
using TokenList = std::vector<Token>;

inline bool IsDigitChar(char ch) {
    return ch >= '0' && ch <= '9';
}

inline bool IsLetterChar(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

inline Token MakeToken(size_t line, size_t column, TokenType type, const std::string& value) {
    return Token(line, column, type, value);
}

inline Token MakeErrorToken(size_t line, size_t column, const std::string& msg) {
    return Token(line, column, TokenType::ERROR, msg);
}

inline Token ConstructToken(size_t lineNum, WordInfo& wordInfo, TokenType tokenType, const std::string& value) {
    Token token = MakeToken(lineNum, wordInfo.GetPosition(), tokenType, value);
    wordInfo.RemoveFromBegin(value.size());
    return token;
}