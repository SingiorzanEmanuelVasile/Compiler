#ifndef COMPILER_PARSER_H
#define COMPILER_PARSER_H

#include "ast_arena.h"
#include "token.h"
#include "source_manager.h"
#include "ast.h"

#include <cstddef>
#include <vector>
#include <string_view>

namespace compiler {
    class Parser {
    public:
        Parser(const SourceManager& sourceManager, const std::vector<Token>& tokens, AstArena& arena)
            : sourceManager_(sourceManager),
              tokens_(tokens),
              arena_(arena)
        {}

        TranslationUnit parseTranslationUnit();
    private:
        const Token& advance();

        bool check(TokenKind kind) const;
        bool match(TokenKind kind);

        const Token& expect(TokenKind kind);


        const SourceManager& sourceManager_;
        AstArena& arena_;

        const std::vector<Token>& tokens_;
        std::size_t current_{};

        Expr* parseIntegerLiteralExpr();
        Expr* parseBoolLiteralExpr();
        Expr* parseNameExpr();

        Expr* parseExpression();
        Expr* parseLogicalOrExpr();
        Expr* parseLogicalAndExpr();
        Expr* parseBitwiseAndExpr();
        Expr* parseBitwiseOrExpr();
        Expr* parseBitwiseXorExpr();
        Expr* parseEqualityExpr();
        Expr* parseRelationalExpr();
        Expr* parseShiftExpr();
        Expr* parseAdditiveExpr();
        Expr* parseMultiplicativeExpr();
        Expr* parseUnaryExpr();
        Expr* parsePostfixExpr();
        Expr* parsePrimaryExpr();
        Expr* parseArrayInitializer();

        Stmt* parseStatement();
        BlockStmt* parseBlockStmt();
        Stmt* parseReturnStmt();
        IfStmt* parseIfStmt();
        WhileStmt* parseWhileStmt();
        BreakStmt* parseBreakStmt();
        ContinueStmt* parseContinueStmt();
        ForStmt* parseForStmt();
        Stmt* parseDeclarationStmt();
        Stmt* parseAssignmentOrExpressionStmt(TokenKind terminator);

        Decl* parseTopLevelDecl();
        FunctionDecl* parseFunctionDecl();
        ParamDecl* parseParameterDecl();
        TypeSyntax* parseTypeSyntax();

    };
}

#endif //COMPILER_PARSER_H