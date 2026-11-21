#include "lexer.h"

namespace compiler {
    Lexer::Lexer(const SourceManager& sourceManager, std::uint32_t file)
        : sourceManager_(sourceManager),
          file_(file)
    {}

    bool Lexer::isAtEnd() const {
        const SourceManager::SourceFile& file = sourceManager_.getFile(file_);
        return position_ >= file.contents.size();
    }

    char Lexer::peek() const {
        if (isAtEnd()) {
            return '\0';
        }

        return sourceManager_.getFile(file_).contents[position_];
    }

    char Lexer::advance() {
        if (isAtEnd()) {
            return '\0';
        }

        return sourceManager_.getFile(file_).contents[position_++];
    }

    bool Lexer::match(char expected) {
        if (isAtEnd() || peek() != expected) {
            return false;
        }

        advance();
        return true;
    }

    void Lexer::skipLineComment() {
        while (!isAtEnd() && peek() != '\n') {
            advance();
        }
    }

    bool Lexer::isDigit(char c) const {
        return c>= '0' && c <= '9';
    }

    bool Lexer::isIdentifierStart(char c) const {
        return (c >= 'a' && c <= 'z') ||
               (c >= 'A' && c <= 'Z') ||
                c == '_';
    }

    bool Lexer::isIdentifierContinue(char c) const {
        return isIdentifierStart(c) || (c >= '0' && c <= '9');
    }

    void Lexer::lexIdentifier(std::vector<Token>& tokens, std::uint32_t begin) {
        while (!isAtEnd() && isIdentifierContinue(peek())) {
            advance();
        }

        const SourceSpan span{file_, begin, position_};
        const std::string_view text = sourceManager_.getText(span);

        TokenKind kind = TokenKind::Identifier;

        if (text == "fn") {
            kind = TokenKind::Fn;
        } else if (text == "let") {
            kind = TokenKind::Let;
        } else if (text == "const") {
            kind = TokenKind::Const;
        } else if (text == "if") {
            kind = TokenKind::If;
        } else if (text == "else") {
            kind = TokenKind::Else;
        } else if (text == "while") {
            kind = TokenKind::While;
        } else if (text == "return") {
            kind = TokenKind::Return;
        } else if (text == "true") {
            kind = TokenKind::True;
        } else if (text == "false") {
            kind = TokenKind::False;
        }

        tokens.push_back(Token{kind, span});
    }

    void Lexer::lexNumber(std::vector<Token>& tokens, std::uint32_t begin) {
        while (!isAtEnd() && isDigit(peek())) {
            advance();
        }

        tokens.push_back(Token{TokenKind::IntegerLiteral, SourceSpan{file_, begin, position_}});
    }

    std::vector<Token> Lexer::lex() {
        std::vector<Token> tokens;

        while (!isAtEnd()) {
            if (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r') {
                advance();
                continue;
            }

            const std::uint32_t begin = position_;
            const char c = advance();

            if (isIdentifierStart(c)) {
                lexIdentifier(tokens, begin);
                continue;
            }

            if (isDigit(c)) {
                lexNumber(tokens, begin);
                continue;
            }

            switch (c) {
                case '(':
                    tokens.push_back(Token{TokenKind::LeftParen, SourceSpan{file_, begin, position_}});
                    break;

                case ')':
                    tokens.push_back(Token{TokenKind::RightParen, SourceSpan{file_, begin, position_}});
                    break;

                case '{':
                    tokens.push_back(Token{TokenKind::LeftBrace, SourceSpan{file_, begin, position_}});
                    break;

                case '}':
                    tokens.push_back(Token{TokenKind::RightBrace, SourceSpan{file_, begin, position_}});
                    break;

                case ':':
                    tokens.push_back(Token{TokenKind::Colon, SourceSpan{file_, begin, position_}});
                    break;

                case ',':
                    tokens.push_back(Token{TokenKind::Comma, SourceSpan{file_, begin, position_}});
                    break;

                case ';':
                    tokens.push_back(Token{TokenKind::Semicolon, SourceSpan{file_, begin, position_}});
                    break;

                case '+':
                    tokens.push_back(Token{TokenKind::Plus, SourceSpan{file_, begin, position_}});
                    break;

                case '*':
                    tokens.push_back(Token{TokenKind::Star, SourceSpan{file_, begin, position_}});
                    break;

                case '%':
                    tokens.push_back(Token{TokenKind::Percent, SourceSpan{file_, begin, position_}});
                    break;

                case '-':
                    tokens.push_back(Token{match('>') ? TokenKind::Arrow : TokenKind::Minus, SourceSpan{file_, begin, position_}});
                    break;

                case '=':
                    tokens.push_back(Token{match('=') ? TokenKind::EqualEqual : TokenKind::Equal, SourceSpan{file_, begin, position_}});
                    break;

                case '!':
                    tokens.push_back(Token{match('=') ? TokenKind::BangEqual : TokenKind::Bang, SourceSpan{file_, begin, position_}});
                    break;

                case '<':
                    tokens.push_back(Token{match('=') ? TokenKind::LessEqual : TokenKind::Less, SourceSpan{file_, begin, position_}});
                    break;

                case '>':
                    tokens.push_back(Token{match('=') ? TokenKind::GreaterEqual : TokenKind::Greater, SourceSpan{file_, begin, position_}});
                    break;

                case '&':
                    tokens.push_back(Token{match('&') ? TokenKind::AndAnd : TokenKind::Invalid,SourceSpan{file_, begin, position_}});
                    break;

                case '|':
                    tokens.push_back(Token{match('|') ? TokenKind::OrOr : TokenKind::Invalid,SourceSpan{file_, begin, position_}});
                    break;

                case '/':
                    if (match('/')) {
                        skipLineComment();
                    }else {
                        tokens.push_back(Token{TokenKind::Slash, SourceSpan{file_, begin, position_}});
                        break;
                    }
                    break;

                default:
                    tokens.push_back(Token{TokenKind::Invalid, SourceSpan{file_, begin, position_}});
                    break;
            }
        }

        tokens.push_back(Token{TokenKind::EndOfFile, SourceSpan{file_, position_, position_}});

        return tokens;
    }
}