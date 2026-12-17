#pragma once

#include <fstream>
#include <string>
#include <vector>

#include "NumberParser.h"
#include "Symbols.h"
#include "Token.h"
#include "KeywordsConfig.h"

class Lexer {
public:
    Lexer()
        : m_keywords(KeywordsConfig::DefaultPath())
    {
    }

    explicit Lexer(const std::string& keywordsPath)
        : m_keywords(keywordsPath)
    {
    }

    explicit Lexer(const KeywordsConfig& keywords)
        : m_keywords(keywords)
    {
    }

    TokenList Tokenize(std::ifstream& file) {
        TokenList result{};

        std::string line;
        size_t lineNum = 0;
        while (std::getline(file, line)) {
            lineNum++;
            auto parsed = ParseLine(line, lineNum);
            result.reserve(result.size() + parsed.size());
            result.insert(result.end(), parsed.begin(), parsed.end());
        }

        if (m_inMultilineComment) {
            const auto msg = "unterminated multiline comment";
            result.push_back(MakeErrorToken(m_commentOpenLine, m_commentOpenCol, msg));
            m_inMultilineComment = false;
        }

        return result;
    }

private:
    bool m_inMultilineComment = false;
    size_t m_commentOpenLine = 0;
    size_t m_commentOpenCol = 0;
    KeywordsConfig m_keywords;

    static bool IsIdentifierStart(char ch) {
        return IsLetterChar(ch) || ch == Symbols::Underscore();
    }

    static bool IsIdentifierChar(char ch) {
        return IsIdentifierStart(ch) || IsDigitChar(ch);
    }

    static bool IsNumberStart(const std::string& word) {
        if (word.empty()) {
            return false;
        }
        if (IsDigitChar(word[0])) {
            return true;
        }
        if (word[0] == Symbols::Dot() && word.size() > 1 && IsDigitChar(word[1])) {
            return true;
        }
        return false;
    }

    static bool IsOperatorChar(char ch) {
        return ch == Symbols::Assign() || ch == Symbols::Bang() || ch == Symbols::Less() ||
               ch == Symbols::Greater() || ch == Symbols::Ampersand() || ch == Symbols::Pipe() ||
               ch == Symbols::Percent() || ch == Symbols::Caret() || ch == Symbols::Tilde();
    }

    static bool IsSeparatorChar(char ch) {
        return ch == Symbols::Comma() || ch == Symbols::Dot() || ch == Symbols::Colon() ||
               ch == Symbols::Semicolon() || ch == Symbols::OpenParen() ||
               ch == Symbols::CloseParen() || ch == Symbols::LeftBrace() ||
               ch == Symbols::RightBrace() || ch == Symbols::LeftBracket() ||
               ch == Symbols::RightBracket();
    }

    static bool IsSpecialChar(char ch) {
        return ch == Symbols::Plus() || ch == Symbols::Minus() ||
               ch == Symbols::Asterisk() || ch == Symbols::Slash();
    }

    static WordInfoList ExtractWords(const std::string& line) {
        WordInfoList result{};
        size_t pos = 0;
        bool inString = false;

        while (pos < line.size()) {
            while (pos < line.size() && !inString && line[pos] == Symbols::Space()) {
                ++pos;
            }
            if (pos >= line.size()) {
                break;
            }

            const size_t start = pos;

            if (line[pos] == Symbols::Slash() && pos + 1 < line.size() && line[pos + 1] == Symbols::Slash()) {
                result.emplace_back(line.substr(pos), pos);
                break;
            }

            while (pos < line.size()) {
                const char c = line[pos];
                if (inString) {
                    if (c == Symbols::Backslash() && pos + 1 < line.size()) {
                        pos += 2;
                        continue;
                    }
                    if (c == Symbols::Quote()) {
                        inString = false;
                    }
                    pos++;
                } else {
                    if (c == Symbols::Quote()) {
                        inString = true;
                        pos++;
                    } else if (c == Symbols::Space()) {
                        break;
                    } else if (c == Symbols::Slash() && pos + 1 < line.size() && line[pos + 1] == Symbols::Slash()) {
                        break;
                    } else {
                        pos++;
                    }
                }
            }

            if (pos > start) {
                result.emplace_back(line.substr(start, pos - start), start);
            }
        }

        return result;
    }

    void ProcessMultilineComment(WordInfo& wordInfo, size_t lineNum, TokenList& result) {
        const std::string word = wordInfo.GetWord();
        const size_t closePos = word.find(Symbols::CloseComment());
        if (closePos == std::string::npos) {
            wordInfo.Clear();
            return;
        }

        const size_t tokenPos = wordInfo.GetPosition() + closePos;
        wordInfo.RemoveFromBegin(closePos + Symbols::CloseComment().size());
        m_inMultilineComment = false;
        result.push_back(Token(lineNum, tokenPos, TokenType::CLOSEMULTILINECOMMENT, Symbols::CloseComment()));
    }

    Token ParseIdentifier(WordInfo& wordInfo, size_t lineNum) {
        const std::string word = wordInfo.GetWord();
        size_t pos = 0;
        while (pos < word.size() && IsIdentifierChar(word[pos])) {
            ++pos;
        }
        const std::string value = word.substr(0, pos);
        const TokenType type = m_keywords.Contains(value) ? TokenType::KEYWORD : TokenType::IDENTIFIER;
        Token token(lineNum, wordInfo.GetPosition(), type, value);
        wordInfo.RemoveFromBegin(pos);
        return token;
    }

    Token ParseString(WordInfo& wordInfo, size_t lineNum) {
        const std::string word = wordInfo.GetWord();
        const size_t startCol = wordInfo.GetPosition();
        size_t pos = 1;

        while (pos < word.size()) {
            if (word[pos] == Symbols::Backslash()) {
                pos += 2;
                continue;
            }
            if (word[pos] == Symbols::Quote()) {
                const std::string value = word.substr(0, pos + 1);
                wordInfo.RemoveFromBegin(pos + 1);
                return MakeToken(lineNum, startCol, TokenType::STRING, value);
            }
            pos++;
        }

        wordInfo.Clear();
        const auto msg = "unterminated string: " + word;
        return MakeErrorToken(lineNum, startCol, msg);
    }

    Token ParseOperator(WordInfo& wordInfo, size_t lineNum) {
        const std::string word = wordInfo.GetWord();
        const char first = word[0];

        std::string value{first};
        if (word.size() > 1) {
            const char second = word[1];
            const bool twoChar =
                (first == Symbols::Assign() && second == Symbols::Assign()) ||
                (first == Symbols::Bang() && second == Symbols::Assign()) ||
                (first == Symbols::Less() && second == Symbols::Assign()) ||
                (first == Symbols::Less() && second == Symbols::Less()) ||
                (first == Symbols::Greater() && second == Symbols::Assign()) ||
                (first == Symbols::Greater() && second == Symbols::Greater()) ||
                (first == Symbols::Ampersand() && second == Symbols::Ampersand()) ||
                (first == Symbols::Pipe() && second == Symbols::Pipe());
            if (twoChar) {
                value += second;
            }
        }

        return ConstructToken(lineNum, wordInfo, TokenType::OPERATOR, value);
    }

    static Token ParseSeparator(WordInfo& wordInfo, size_t lineNum) {
        const char ch = wordInfo.GetWord()[0];
        TokenType type;
        switch (ch) {
            case Symbols::Comma(): type = TokenType::COMMA; break;
            case Symbols::Dot(): type = TokenType::DOT; break;
            case Symbols::Colon(): type = TokenType::COLON; break;
            case Symbols::Semicolon(): type = TokenType::SEMICOLON; break;
            case Symbols::OpenParen(): type = TokenType::OPENPARENTHESIS; break;
            case Symbols::CloseParen(): type = TokenType::CLOSEPARENTHESIS; break;
            case Symbols::LeftBrace(): type = TokenType::LEFTBRACE; break;
            case Symbols::RightBrace(): type = TokenType::RIGHTBRACE; break;
            case Symbols::LeftBracket(): type = TokenType::LEFTBRACKET; break;
            case Symbols::RightBracket(): type = TokenType::RIGHTBRACKET; break;
            default:
                return ConstructToken(lineNum, wordInfo, TokenType::ERROR, std::string{ch});
        }
        return ConstructToken(lineNum, wordInfo, type, std::string{ch});
    }

    Token ParseSpecial(WordInfo& wordInfo, size_t lineNum) {
        const std::string word = wordInfo.GetWord();
        const char first = word[0];

        if (first == Symbols::Plus()) {
            return ConstructToken(lineNum, wordInfo, TokenType::PLUS, std::string{first});
        }
        if (first == Symbols::Minus()) {
            return ConstructToken(lineNum, wordInfo, TokenType::MINUS, std::string{first});
        }
        if (first == Symbols::Asterisk()) {
            if (word.size() > 1 && word[1] == Symbols::Asterisk()) {
                return ConstructToken(lineNum, wordInfo, TokenType::EXPONENT, Symbols::ExponentOp());
            }
            return ConstructToken(lineNum, wordInfo, TokenType::MULTIPLY, std::string{first});
        }
        if (first == Symbols::Slash()) {
            if (word.size() > 1 && word[1] == Symbols::Slash()) {
                Token token(lineNum, wordInfo.GetPosition(), TokenType::SINGLELINECOMMENT, word);
                wordInfo.Clear();
                return token;
            }
            if (word.size() > 1 && word[1] == Symbols::Asterisk()) {
                m_inMultilineComment = true;
                m_commentOpenLine = lineNum;
                m_commentOpenCol = wordInfo.GetPosition();
                return ConstructToken(lineNum, wordInfo, TokenType::OPENMULTILINECOMMENT,
                                      Symbols::OpenComment());
            }
            return ConstructToken(lineNum, wordInfo, TokenType::DIVIDE, std::string{first});
        }

        return ConstructToken(lineNum, wordInfo, TokenType::ERROR, std::string{first});
    }

    Token ParseError(WordInfo& wordInfo, size_t lineNum) {
        const char ch = wordInfo.GetWord()[0];
        return ConstructToken(lineNum, wordInfo, TokenType::ERROR, std::string{ch});
    }

    void ParseWord(WordInfo& wordInfo, size_t lineNum, TokenList& result) {
        while (!wordInfo.IsEmpty()) {
            if (m_inMultilineComment) {
                ProcessMultilineComment(wordInfo, lineNum, result);
                continue;
            }

            if (wordInfo.GetWord()[0] == Symbols::Space()) {
                wordInfo.RemoveFromBegin(1);
                continue;
            }

            const char first = wordInfo.GetWord()[0];

            if (IsIdentifierStart(first)) {
                result.push_back(ParseIdentifier(wordInfo, lineNum));
            } else if (IsNumberStart(wordInfo.GetWord())) {
                result.push_back(NumberParser::Parse(wordInfo, lineNum));
            } else if (first == Symbols::Quote()) {
                result.push_back(ParseString(wordInfo, lineNum));
            } else if (IsOperatorChar(first)) {
                result.push_back(ParseOperator(wordInfo, lineNum));
            } else if (IsSeparatorChar(first)) {
                result.push_back(ParseSeparator(wordInfo, lineNum));
            } else if (IsSpecialChar(first)) {
                result.push_back(ParseSpecial(wordInfo, lineNum));
            } else {
                result.push_back(ParseError(wordInfo, lineNum));
            }
        }
    }

    TokenList ParseLine(const std::string& line, size_t lineNum) {
        const auto words = ExtractWords(line);
        TokenList result{};
        for (auto word : words) {
            ParseWord(word, lineNum, result);
        }
        return result;
    }
};