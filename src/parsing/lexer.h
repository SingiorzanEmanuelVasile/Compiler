#ifndef COMPILER_LEXER_H
#define COMPILER_LEXER_H

#include <cstdint>
#include <vector>

#include "source_manager.h"
#include "token.h"

namespace compiler {
    class Lexer {
    public:
        Lexer(const SourceManager& sourceManager, std::uint32_t file);

        std::vector<Token> lex();

    private:
        bool isAtEnd() const;
        char peek() const;
        char advance();
        bool match(char expected);
        void skipLineComment();
        bool isIdentifierStart(char c) const;
        bool isIdentifierContinue(char c) const;
        bool isDigit(char c) const;

        void lexNumber(std::vector<Token>& tokens, std::uint32_t begin);
        void lexIdentifier(std::vector<Token>& tokens, std::uint32_t begin);

        const SourceManager& sourceManager_;
        std::uint32_t file_;
        std::uint32_t position_{};
    };
}

#endif //COMPILER_LEXER_H