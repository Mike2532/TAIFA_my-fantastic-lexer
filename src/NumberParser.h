#pragma once

#include <optional>
#include <string>

#include "Symbols.h"
#include "Token.h"

enum class NumberPrefix { BIN, OCT, HEX };

class NumberParser {
public:
    static Token Parse(WordInfo& wordInfo, size_t lineNum) {
        const std::string word = wordInfo.GetWord();
        const size_t startCol = wordInfo.GetPosition();

        const auto prefix = CheckPrefix(word);
        const std::string extracted = prefix.has_value()
            ? ExtractPrefixedNumber(word, prefix.value())
            : ExtractDecimalNumber(word);

        if (extracted.empty()) {
            const auto msg = "cannot extract number from: " + word;
            wordInfo.RemoveFromBegin(1);
            return MakeErrorToken(lineNum, startCol, msg);
        }

        const auto error = prefix.has_value()
            ? ValidatePrefixedNumber(extracted, lineNum, startCol, prefix.value())
            : ValidateDecimalNumber(extracted, lineNum, startCol);
        if (error.has_value()) {
            wordInfo.RemoveFromBegin(extracted.size());
            return error.value();
        }

        const TokenType type = GetTokenType(extracted, prefix);
        wordInfo.RemoveFromBegin(extracted.size());
        return MakeToken(lineNum, startCol, type, extracted);
    }

private:
    static bool IsDigitForBase(char c, NumberPrefix prefix) {
        switch (prefix) {
            case NumberPrefix::BIN:
                return c == Symbols::Zero() || c == Symbols::One();
            case NumberPrefix::OCT:
                return c >= '0' && c <= '7';
            case NumberPrefix::HEX:
                return (c >= '0' && c <= '9') ||
                       (c >= 'a' && c <= 'f') ||
                       (c >= 'A' && c <= 'F');
        }
        return false;
    }

    static bool IsDigitForBase(char c, std::optional<NumberPrefix> prefix) {
        if (!prefix.has_value()) {
            return IsDigitChar(c);
        }
        return IsDigitForBase(c, prefix.value());
    }

    static std::optional<NumberPrefix> CheckPrefix(const std::string& str) {
        if (str.size() < 2 || str[0] != Symbols::Zero()) {
            return std::nullopt;
        }
        if (str[1] == Symbols::BinMarker()) { return NumberPrefix::BIN; }
        if (str[1] == Symbols::OctMarker()) { return NumberPrefix::OCT; }
        if (str[1] == Symbols::HexMarker()) { return NumberPrefix::HEX; }
        return std::nullopt;
    }

    static std::string GetAllowedChars(NumberPrefix prefix) {
        switch (prefix) {
            case NumberPrefix::BIN:
                return std::string{Symbols::Zero(), Symbols::One(), Symbols::Underscore()};
            case NumberPrefix::OCT: {
                std::string allowed = "01234567";
                allowed += Symbols::Underscore();
                return allowed;
            }
            case NumberPrefix::HEX: {
                std::string allowed = "0123456789abcdefABCDEF";
                allowed += Symbols::Underscore();
                return allowed;
            }
        }
        return {};
    }

    static std::string ExtractPrefixedNumber(const std::string& word, NumberPrefix prefix) {
        const std::string allowed = GetAllowedChars(prefix);
        size_t pos = 2;
        while (pos < word.size() && allowed.find(word[pos]) != std::string::npos) {
            ++pos;
        }
        while (pos < word.size() && IsDigitChar(word[pos])) {
            ++pos;
        }
        return word.substr(0, pos);
    }

    static std::string ExtractDecimalNumber(const std::string& word) {
        size_t pos = 0;
        bool seenDigit = false;
        bool seenExp = false;

        while (pos < word.size()) {
            const char c = word[pos];
            if (IsDigitChar(c)) {
                seenDigit = true;
                pos++;
            } else if (c == Symbols::Underscore()) {
                pos++;
            } else if (c == Symbols::Dot() && CanConsumeDot(word, pos)) {
                pos++;
            } else if (CanConsumeExp(c, seenExp, seenDigit)) {
                seenExp = true;
                pos++;
            } else if (CanConsumeExpSign(word, pos, seenExp)) {
                pos++;
            } else {
                break;
            }
        }
        return word.substr(0, pos);
    }

    static bool CanConsumeDot(const std::string& word, size_t pos) {
        if (pos + 1 >= word.size()) {
            return false;
        }
        const char next = word[pos + 1];
        auto isDigit = IsDigitChar(next);
        auto nextIsExponent = next == Symbols::ExponentLower() || next == Symbols::ExponentUpper();
        auto isUnderscore = next == Symbols::Underscore();
        if (isDigit || nextIsExponent || isUnderscore) {
            return true;
        }
        return false;
    }

    static bool CanConsumeExp(char c, bool seenExp, bool seenDigit) {
        return (c == Symbols::ExponentLower() || c == Symbols::ExponentUpper()) && !seenExp && seenDigit;
    }

    static bool CanConsumeExpSign(const std::string& word, size_t pos, bool seenExp) {
        if (!seenExp || pos == 0) {
            return false;
        }
        const char c = word[pos];
        if (c != Symbols::Plus() && c != Symbols::Minus()) {
            return false;
        }
        const char prev = word[pos - 1];
        return prev == Symbols::ExponentLower() || prev == Symbols::ExponentUpper();
    }

    static std::optional<Token> ValidatePrefixedNumber(const std::string& num, size_t lineNum, size_t startCol, NumberPrefix prefix) {
        if (num.size() < 3) {
            const auto msg = "number with prefix requires at least one digit: " + num;
            return MakeErrorToken(lineNum, startCol, msg);
        }

        for (size_t i = 2; i < num.size(); ++i) {
            if (num[i] == Symbols::Underscore()) { continue; }
            if (!IsDigitForBase(num[i], prefix)) {
                const auto msg = "invalid digit after prefix: " + num;
                return MakeErrorToken(lineNum, startCol, msg);
            }
        }

        return ValidateSeparators(num, lineNum, startCol, 2, prefix);
    }

    static std::optional<Token> ValidateDecimalNumber(const std::string& num, size_t lineNum, size_t startCol) {
        if (num.empty()) {
            const auto msg = "empty number";
            return MakeErrorToken(lineNum, startCol, msg);
        }

        const auto sepError = ValidateSeparators(num, lineNum, startCol, 0, std::nullopt);
        if (sepError.has_value()) {
            return sepError;
        }

        const auto dotError = ValidateLeadingDot(num, lineNum, startCol);
        if (dotError.has_value()) {
            return dotError;
        }

        const auto structError = ValidateDecimalStructure(num, lineNum, startCol);
        if (structError.has_value()) {
            return structError;
        }

        return ValidateExponent(num, lineNum, startCol);
    }

    static std::optional<Token> ValidateDecimalStructure(const std::string& num, size_t lineNum, size_t startCol) {
        const size_t dotError = FindExtraDot(num);
        if (dotError != std::string::npos) {
            const auto msg = "multiple dots in number: " + num;
            return MakeErrorToken(lineNum, startCol + dotError, msg);
        }

        const size_t ePos = num.find_first_of(
            std::string{Symbols::ExponentLower(), Symbols::ExponentUpper()});
        if (ePos != std::string::npos) {
            const size_t dotAfterE = num.find(Symbols::Dot(), ePos);
            if (dotAfterE != std::string::npos) {
                const auto msg = "dot after exponent: " + num;
                return MakeErrorToken(lineNum, startCol + dotAfterE, msg);
            }
        }
        return std::nullopt;
    }

    static size_t FindExtraDot(const std::string& num) {
        size_t count = 0;
        for (size_t i = 0; i < num.size(); ++i) {
            if (num[i] == Symbols::Dot()) {
                count++;
                if (count == 2) { return i; }
            }
        }
        return std::string::npos;
    }

    static std::optional<Token> ValidateSeparators(const std::string& num, size_t lineNum, size_t startCol, size_t startIdx, std::optional<NumberPrefix> prefix) {
        for (size_t i = startIdx; i < num.size(); ++i) {
            if (num[i] != Symbols::Underscore()) {
                continue;
            }
            if (i == startIdx || i == num.size() - 1) {
                const auto msg = "invalid separator placement: " + num;
                return MakeErrorToken(lineNum, startCol + i, msg);
            }
            if (num[i - 1] == Symbols::Underscore() || num[i + 1] == Symbols::Underscore()) {
                const auto msg = "consecutive separators: " + num;
                return MakeErrorToken(lineNum, startCol + i, msg);
            }
            if (!IsDigitForBase(num[i - 1], prefix) || !IsDigitForBase(num[i + 1], prefix)) {
                const auto msg = "separator must be between digits: " + num;
                return MakeErrorToken(lineNum, startCol + i, msg);
            }
        }
        return std::nullopt;
    }

    static std::optional<Token> ValidateLeadingDot(const std::string& num, size_t lineNum, size_t startCol) {
        if (num[0] != Symbols::Dot()) {
            return std::nullopt;
        }
        if (num.size() < 2 || !IsDigitChar(num[1])) {
            const auto msg = "float must have digit after dot: " + num;
            return MakeErrorToken(lineNum, startCol, msg);
        }
        return std::nullopt;
    }

    static std::optional<Token> ValidateExponent(const std::string& num, size_t lineNum, size_t startCol) {
        const size_t ePos = num.find_first_of(std::string{Symbols::ExponentLower(), Symbols::ExponentUpper()});
        if (ePos == std::string::npos) {
            return std::nullopt;
        }

        const auto beforeError = ValidateExponentBefore(num, ePos, lineNum, startCol);
        if (beforeError.has_value()) {
            return beforeError;
        }
        return ValidateExponentAfter(num, ePos, lineNum, startCol);
    }

    static std::optional<Token> ValidateExponentBefore(const std::string& num, size_t ePos, size_t lineNum, size_t startCol) {
        if (ePos == 0) {
            const auto msg = "exponent must have digit before: " + num;
            return MakeErrorToken(lineNum, startCol + ePos, msg);
        }
        const char prev = num[ePos - 1];
        if (prev == Symbols::Dot()) {
            if (ePos < 2 || !IsDigitChar(num[ePos - 2])) {
                const auto msg = "exponent after dot requires digit before dot: " + num;
                return MakeErrorToken(lineNum, startCol + ePos, msg);
            }
            return std::nullopt;
        }
        if (!IsDigitChar(prev)) {
            const auto msg = "exponent must have digit before: " + num;
            return MakeErrorToken(lineNum, startCol + ePos, msg);
        }
        return std::nullopt;
    }

    static std::optional<Token> ValidateExponentAfter(const std::string& num, size_t ePos, size_t lineNum, size_t startCol) {
        size_t afterE = ePos + 1;
        if (afterE < num.size() &&
            (num[afterE] == Symbols::Plus() || num[afterE] == Symbols::Minus())) {
            afterE++;
        }
        if (afterE >= num.size() || !IsDigitChar(num[afterE])) {
            const auto msg = "exponent must have digit after: " + num;
            return MakeErrorToken(lineNum, startCol + ePos, msg);
        }
        return std::nullopt;
    }

    static TokenType GetTokenType(const std::string& num, std::optional<NumberPrefix> prefix) {
        if (prefix.has_value()) {
            switch (prefix.value()) {
                case NumberPrefix::BIN: return TokenType::BINARY;
                case NumberPrefix::OCT: return TokenType::OCTAL;
                case NumberPrefix::HEX: return TokenType::HEXADECIMAL;
            }
        }
        if (num.find(Symbols::Dot()) != std::string::npos) { return TokenType::FLOAT; }
        if (num.find_first_of(std::string{Symbols::ExponentLower(), Symbols::ExponentUpper()})
            != std::string::npos) { return TokenType::FLOAT; }
        return TokenType::INTEGER;
    }
};