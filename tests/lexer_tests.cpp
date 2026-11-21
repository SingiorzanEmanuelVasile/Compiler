#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

#include "../src/parsing/lexer.h"
#include "../src/parsing/source_manager.h"
#include "../src/parsing/token.h"

using compiler::Lexer;
using compiler::SourceManager;
using compiler::Token;
using compiler::TokenKind;

void require(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr<<"FAILED: "<<message<<"\n";
        std::exit(1);
    }
}

void expectKinds(const std::vector<Token>& tokens, const std::vector<TokenKind>& expected) {
    require(tokens.size() == expected.size(), "wrong token count");

    for (std::size_t i = 0; i < expected.size(); ++i) {
        require(tokens[i].kind == expected[i], "wrong token kind");
    }
}

void testBasicFunction() {
    SourceManager sourceManager;

    const std::uint32_t file = sourceManager.addSource(
        "test.lang",
        "fn main() -> i64 { return 42; }"
    );

    Lexer lexer(sourceManager, file);
    const std::vector<Token> tokens = lexer.lex();

    expectKinds(tokens, {
        TokenKind::Fn,
        TokenKind::Identifier,
        TokenKind::LeftParen,
        TokenKind::RightParen,
        TokenKind::Arrow,
        TokenKind::Identifier,
        TokenKind::LeftBrace,
        TokenKind::Return,
        TokenKind::IntegerLiteral,
        TokenKind::Semicolon,
        TokenKind::RightBrace,
        TokenKind::EndOfFile
    });

    require(sourceManager.getText(tokens[0].span) == "fn",
            "wrong text for fn");

    require(sourceManager.getText(tokens[1].span) == "main",
            "wrong text for main");

    require(sourceManager.getText(tokens[8].span) == "42",
            "wrong text for integer literal");
}

void testOperators() {
    SourceManager sourceManager;

    const std::uint32_t file = sourceManager.addSource(
        "test.lang",
        "a == b != c <= d >= e -> f && g || h"
    );

    Lexer lexer(sourceManager, file);
    const std::vector<Token> tokens = lexer.lex();

    expectKinds(tokens, {
        TokenKind::Identifier,
        TokenKind::EqualEqual,
        TokenKind::Identifier,
        TokenKind::BangEqual,
        TokenKind::Identifier,
        TokenKind::LessEqual,
        TokenKind::Identifier,
        TokenKind::GreaterEqual,
        TokenKind::Identifier,
        TokenKind::Arrow,
        TokenKind::Identifier,
        TokenKind::AndAnd,
        TokenKind::Identifier,
        TokenKind::OrOr,
        TokenKind::Identifier,
        TokenKind::EndOfFile
    });
}

void testKeywordsAndIdentifiers() {
    SourceManager sourceManager;

    const std::uint32_t file = sourceManager.addSource(
        "test.lang",
        "fn function return returned true trueValue while whileLoop"
    );

    Lexer lexer(sourceManager, file);
    const std::vector<Token> tokens = lexer.lex();

    expectKinds(tokens, {
        TokenKind::Fn,
        TokenKind::Identifier,

        TokenKind::Return,
        TokenKind::Identifier,

        TokenKind::True,
        TokenKind::Identifier,

        TokenKind::While,
        TokenKind::Identifier,

        TokenKind::EndOfFile
    });
}

void testLineComments() {
    SourceManager sourceManager;

    const std::uint32_t file = sourceManager.addSource(
        "test.lang",
        "let x = 5; // this is ignored\n"
        "return x;"
    );

    Lexer lexer(sourceManager, file);
    const std::vector<Token> tokens = lexer.lex();

    expectKinds(tokens, {
        TokenKind::Let,
        TokenKind::Identifier,
        TokenKind::Equal,
        TokenKind::IntegerLiteral,
        TokenKind::Semicolon,

        TokenKind::Return,
        TokenKind::Identifier,
        TokenKind::Semicolon,

        TokenKind::EndOfFile
    });
}

void testInvalidCharacter() {
    SourceManager sourceManager;

    const std::uint32_t file = sourceManager.addSource(
        "test.lang",
        "@"
    );

    Lexer lexer(sourceManager, file);
    const std::vector<Token> tokens = lexer.lex();

    expectKinds(tokens, {
        TokenKind::Invalid,
        TokenKind::EndOfFile
    });

    require(sourceManager.getText(tokens[0].span) == "@",
            "invalid token has wrong span");
}

void testWhitespace() {
    SourceManager sourceManager;

    const std::uint32_t file = sourceManager.addSource(
        "test.lang",
        " \t\n\r  return   123   ;  "
    );

    Lexer lexer(sourceManager, file);
    const std::vector<Token> tokens = lexer.lex();

    expectKinds(tokens, {
        TokenKind::Return,
        TokenKind::IntegerLiteral,
        TokenKind::Semicolon,
        TokenKind::EndOfFile
    });
}

int main() {
    testBasicFunction();
    testOperators();
    testKeywordsAndIdentifiers();
    testLineComments();
    testInvalidCharacter();
    testWhitespace();

    std::cout << "All lexer tests passed!\n";
    return 0;
}