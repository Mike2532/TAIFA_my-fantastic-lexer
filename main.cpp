#include <fstream>
#include <iostream>
#include <string>

#include "src/Lexer.h"
#include "src/Printer.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <file>\n";
        return 1;
    }

    const std::string filename = argv[1];
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: could not open file '" << filename << "'\n";
        return 1;
    }

    std::cout << "Tokens from file: " << filename << "\n\n";

    try {
        Lexer lexer;

        const TokenList tokens = lexer.Tokenize(file);
        PrintTokens(tokens);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
