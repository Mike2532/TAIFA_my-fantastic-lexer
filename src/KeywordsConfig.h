#pragma once

#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_set>

class KeywordsConfig {
public:
    static constexpr const char* DefaultPath() {
        return "cfg/keywords.txt";
    }

    explicit KeywordsConfig(const std::string& path = DefaultPath()) {
        Load(path);
    }

    [[nodiscard]] bool Contains(const std::string& word) const {
        return m_keywords.contains(word);
    }

    [[nodiscard]] size_t Size() const {
        return m_keywords.size();
    }

private:
    std::unordered_set<std::string> m_keywords;

    void Load(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            const auto msg = "Could not open keywords file: " + path;
            throw std::runtime_error(msg);
        }

        std::string line;
        while (std::getline(file, line)) {
            TrimTrailing(line);
            if (!line.empty()) {
                m_keywords.insert(line);
            }
        }
    }

    static void TrimTrailing(std::string& line) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) {
            line.pop_back();
        }
    }
};