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
        LeftBracket,
        RightBracket,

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
        OrOr,

        And,
        Or,
        Xor,
        Tilde,
        ShiftLeft,
        ShiftRight,

        Break,
        Continue,
        For
    };

    struct Token {
        TokenKind kind;
        SourceSpan span;
    };
}

#endif //COMPILER_TOKEN_H