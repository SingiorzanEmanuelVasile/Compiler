#ifndef COMPILER_TOKEN_H
#define COMPILER_TOKEN_H

#include "source_span.h"

namespace compiler {
    enum class TokenKind {
        EndOfFile,
        Invalid,

        Identifier,
        IntegerLiteral,

        Fn,
        Let,
        Const,
        If,
        Else,
        While,
        Return,
        True,
        False,

        LeftParen,
        RightParen,
        LeftBrace,
        RightBrace,
        Colon,
        Comma,
        Semicolon,

        Arrow,
        Plus,
        Minus,
        Star,
        Slash,
        Percent,
        Equal,
        EqualEqual,
        Bang,
        BangEqual,
        Less,
        LessEqual,
        Greater,
        GreaterEqual,
        AndAnd,
        OrOr
    };

    struct Token {
        TokenKind kind;
        SourceSpan span;
    };
}

#endif //COMPILER_TOKEN_H