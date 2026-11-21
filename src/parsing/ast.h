#ifndef COMPILER_AST_H
#define COMPILER_AST_H

#include <cstdint>
#include <vector>
#include <utility>

#include "source_span.h"

namespace compiler {
    struct ParamDecl;
    struct Type;
    struct Symbol;

    enum class ExprKind {
        IntegerLiteral,
        BoolLiteral,
        Name,
        Unary,
        Binary,
        Call
    };

    enum class StmtKind {
        Block,
        Return,
        If,
        While,
        Assignment,
        Expression,
        Declaration
    };

    enum class TypeSyntaxKind {
        Name
    };

    enum class UnaryOp {
        Negate,
        LogicalNot
    };

    enum class BinaryOp {
        Add,
        Substract,
        Multiply,
        Divide,
        Remainder,

        Equal,
        NotEqual,
        Less,
        LessEqual,
        Greater,
        GreaterEqual,

        LogicalAnd,
        LogicalOr
    };

    enum class DeclKind {
        Function,
        Variable,
        Parameter
    };


    // ============================================================================== //
    // ================================== STRUCTS =================================== //
    // ============================================================================== //


    // ================================== EXPRESSIONS =============================== //

    struct Expr{
        ExprKind kind;
        SourceSpan span;

        const Type* type{};

        Expr(ExprKind kind, SourceSpan span)
            : kind(kind), span(span) {
        }
    };

    struct IntegerLiteralExpr : Expr {
        std::int64_t value{};

        IntegerLiteralExpr(SourceSpan span, std::int64_t value)
            : Expr(ExprKind::IntegerLiteral, span), value(value) {
        }
    };

    struct NameExpr : Expr {
        Symbol* symbol{};

        NameExpr(SourceSpan span)
            : Expr(ExprKind::Name, span) {
        }
    };

    struct BoolLiteralExpr : Expr {
        bool value{};

        BoolLiteralExpr(SourceSpan span, bool value)
            : Expr(ExprKind::BoolLiteral, span),
              value(value) {
        }
    };

    struct UnaryExpr : Expr {
        UnaryOp op;
        Expr* operand{};

        UnaryExpr(SourceSpan span, UnaryOp op, Expr* operand)
            : Expr(ExprKind::Unary, span),
              op(op),
              operand(operand) {
        }
    };

    struct BinaryExpr : Expr {
        Expr* left{};
        BinaryOp op;
        Expr* right{};

        BinaryExpr(SourceSpan span, Expr* left, BinaryOp op, Expr* right)
            : Expr(ExprKind::Binary, span),
              left(left),
              op(op),
              right(right) {
        }
    };

    struct CallExpr : Expr {
        Expr* callee{};
        std::vector<Expr*> arguments;

        CallExpr(SourceSpan span, Expr* callee, std::vector<Expr*> arguments)
            : Expr(ExprKind::Call, span),
              callee(callee),
              arguments(std::move(arguments)) {
        }
    };


    // ================================== DECLARATIONS =================================== //


    struct Decl {
        DeclKind kind;
        SourceSpan span;

        Symbol* symbol{};

        Decl(DeclKind kind, SourceSpan span)
            : kind(kind), span(span) {
        }
    };

    struct TypeSyntax;
    struct BlockStmt;
    struct VarDecl : Decl {
        SourceSpan nameSpan;
        TypeSyntax* type{};
        Expr* initializer;
        bool isMutable{};

        VarDecl(SourceSpan span, SourceSpan nameSpan, TypeSyntax* type, Expr* initializer, bool isMutable)
            : Decl(DeclKind::Variable, span),
              nameSpan(nameSpan),
              type(type),
              initializer(initializer),
              isMutable(isMutable) {
        }
    };

    struct FunctionDecl : Decl {
        SourceSpan nameSpan;
        std::vector<ParamDecl*> parameters;
        TypeSyntax* returnType{};
        BlockStmt* body{};

        FunctionDecl(SourceSpan span, SourceSpan nameSpan, std::vector<ParamDecl*> parameters, TypeSyntax* returnType, BlockStmt* body)
            : Decl(DeclKind::Function, span),
              nameSpan(nameSpan),
              parameters(std::move(parameters)),
              returnType(returnType),
              body(body) {
        }
    };

    struct ParamDecl : Decl {
        SourceSpan nameSpan;
        TypeSyntax* type;

        ParamDecl(SourceSpan span, SourceSpan nameSpan, TypeSyntax* type)
            : Decl(DeclKind::Parameter, span),
              nameSpan(nameSpan),
              type(type)
        {}
    };

    // ================================== STATEMENTS =================================== //

    struct Stmt {
        StmtKind kind;
        SourceSpan span;

        Stmt(StmtKind kind, SourceSpan span)
            : kind(kind), span(span) {
        }
    };

    struct BlockStmt : Stmt {
        std::vector<Stmt*> statements;

        BlockStmt(SourceSpan span, std::vector<Stmt*> statements)
            : Stmt(StmtKind::Block, span), statements(std::move(statements)) {
        }
    };

    struct IfStmt : Stmt {
        Expr* condition{};
        BlockStmt* thenBranch{};
        Stmt* elseBranch{};

        IfStmt(SourceSpan span, Expr* condition, BlockStmt* thenBranch, Stmt* elseBranch)
            : Stmt(StmtKind::If, span),
              condition(condition),
              thenBranch(thenBranch),
              elseBranch(elseBranch) {
        }
    };

    struct WhileStmt : Stmt {
        Expr* condition{};
        BlockStmt* body{};

        WhileStmt(SourceSpan span, Expr* condition, BlockStmt* body)
            : Stmt(StmtKind::While, span),
              condition(condition),
              body(body) {
        }
    };

    struct AssignmentStmt : Stmt {
        Expr* target{};
        Expr* value{};
        AssignmentStmt(SourceSpan span, Expr* target, Expr* value)
            : Stmt(StmtKind::Assignment, span),
              target(target),
              value(value) {
        }
    };

    struct ExpressionStmt: Stmt {
        Expr* expression{};

        ExpressionStmt(SourceSpan span, Expr* expression)
            : Stmt(StmtKind::Expression, span),
              expression(expression) {
        }
    };

    struct DeclStmt : Stmt {
        Decl* declaration{};

        DeclStmt(SourceSpan span, Decl* declaration)
            : Stmt(StmtKind::Declaration, span),
              declaration(declaration) {
        }
    };

    struct ReturnStmt : Stmt {
        Expr* value{};

        ReturnStmt(SourceSpan span, Expr* value)
            : Stmt(StmtKind::Return, span), value(value) {
        }
    };

    // ================================== HELPERS =================================== //

    struct TypeSyntax {
        TypeSyntaxKind kind;
        SourceSpan span;

        TypeSyntax(TypeSyntaxKind kind, SourceSpan span)
            : kind(kind), span(span) {
        }
    };

    struct NameTypeSyntax : TypeSyntax {
        NameTypeSyntax(SourceSpan span)
            : TypeSyntax(TypeSyntaxKind::Name, span) {
        }
    };

    // Represents the AST root for one source file.
    struct TranslationUnit {
        std::uint32_t file{};
        std::vector<Decl*> declarations;

        TranslationUnit(std::uint32_t file, std::vector<Decl*> declarations)
            : file(file),
              declarations(std::move(declarations)) {
        }
    };
}

#endif //COMPILER_AST_H