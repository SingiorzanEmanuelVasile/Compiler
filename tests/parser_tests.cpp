#include "../src/parsing/ast.h"
#include "../src/parsing/ast_arena.h"
#include "../src/parsing/lexer.h"
#include "../src/parsing/parser.h"
#include "../src/parsing/source_manager.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace compiler;

void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(std::string(message));
    }
}

TranslationUnit parseSource(
    SourceManager& sourceManager,
    AstArena& arena,
    std::string source
) {
    std::uint32_t file = sourceManager.addSource(
        "test",
        std::move(source)
    );

    Lexer lexer(sourceManager, file);
    std::vector<Token> tokens = lexer.lex();

    Parser parser(sourceManager, tokens, arena);

    return parser.parseTranslationUnit();
}

void testSimpleFunction() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        "fn main() -> i64 { return 42; }"
    );

    require(unit.declarations.size() == 1,
            "expected one top-level declaration");

    require(unit.declarations[0]->kind == DeclKind::Function,
            "expected function declaration");

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    require(sourceManager.getText(function->nameSpan) == "main",
            "expected function name main");

    require(function->parameters.empty(),
            "expected no parameters");

    require(function->body != nullptr,
            "expected function body");

    require(function->body->statements.size() == 1,
            "expected one statement");

    Stmt* statement = function->body->statements[0];

    require(statement->kind == StmtKind::Return,
            "expected return statement");

    auto* returnStmt =
        static_cast<ReturnStmt*>(statement);

    require(returnStmt->value != nullptr,
            "expected return value");

    require(returnStmt->value->kind == ExprKind::IntegerLiteral,
            "expected integer literal");

    auto* integer =
        static_cast<IntegerLiteralExpr*>(returnStmt->value);

    require(integer->value == 42,
            "expected integer value 42");
}

void testOperatorPrecedence() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        "fn main() -> i64 { return 1 + 2 * 3; }"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    auto* returnStmt =
        static_cast<ReturnStmt*>(function->body->statements[0]);

    require(returnStmt->value->kind == ExprKind::Binary,
            "expected binary expression");

    auto* add =
        static_cast<BinaryExpr*>(returnStmt->value);

    require(add->op == BinaryOp::Add,
            "expected + at root");

    require(add->left->kind == ExprKind::IntegerLiteral,
            "expected integer on left");

    require(add->right->kind == ExprKind::Binary,
            "expected multiplication on right");

    auto* multiply =
        static_cast<BinaryExpr*>(add->right);

    require(multiply->op == BinaryOp::Multiply,
            "expected multiplication");
}

void testLeftAssociativity() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        "fn main() -> i64 { return 10 - 3 - 2; }"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    auto* returnStmt =
        static_cast<ReturnStmt*>(function->body->statements[0]);

    auto* outer =
        static_cast<BinaryExpr*>(returnStmt->value);

    require(outer->op == BinaryOp::Substract,
            "expected subtraction");

    require(outer->left->kind == ExprKind::Binary,
            "expected left-associated subtraction");

    auto* inner =
        static_cast<BinaryExpr*>(outer->left);

    require(inner->op == BinaryOp::Substract,
            "expected inner subtraction");
}

void testFunctionCall() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        "fn main() -> i64 { return add(2, 3); }"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    auto* returnStmt =
        static_cast<ReturnStmt*>(function->body->statements[0]);

    require(returnStmt->value->kind == ExprKind::Call,
            "expected call expression");

    auto* call =
        static_cast<CallExpr*>(returnStmt->value);

    require(call->callee->kind == ExprKind::Name,
            "expected name as callee");

    require(call->arguments.size() == 2,
            "expected two arguments");

    require(sourceManager.getText(call->callee->span) == "add",
            "expected callee add");
}

void testDeclarationsAndAssignment() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        R"(
            fn main() -> i64 {
                let x: i64 = 10;
                const y: i64 = 20;
                x = x + y;
                return x;
            }
        )"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    require(function->body->statements.size() == 4,
            "expected four statements");

    require(function->body->statements[0]->kind == StmtKind::Declaration,
            "expected declaration");

    require(function->body->statements[1]->kind == StmtKind::Declaration,
            "expected declaration");

    require(function->body->statements[2]->kind == StmtKind::Assignment,
            "expected assignment");

    require(function->body->statements[3]->kind == StmtKind::Return,
            "expected return");
}

void testIfElse() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        R"(
            fn main(x: i64) -> i64 {
                if (x > 0) {
                    return x;
                } else {
                    return 0;
                }
            }
        )"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    require(function->parameters.size() == 1,
            "expected one parameter");

    require(function->body->statements.size() == 1,
            "expected one statement");

    require(function->body->statements[0]->kind == StmtKind::If,
            "expected if statement");

    auto* ifStmt =
        static_cast<IfStmt*>(function->body->statements[0]);

    require(ifStmt->condition->kind == ExprKind::Binary,
            "expected binary condition");

    require(ifStmt->thenBranch != nullptr,
            "expected then branch");

    require(ifStmt->elseBranch != nullptr,
            "expected else branch");

    require(ifStmt->elseBranch->kind == StmtKind::Block,
            "expected block as else branch");
}

void testWhile() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        R"(
            fn main() -> i64 {
                let x: i64 = 0;

                while (x < 10) {
                    x = x + 1;
                }

                return x;
            }
        )"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    require(function->body->statements.size() == 3,
            "expected three statements");

    require(function->body->statements[1]->kind == StmtKind::While,
            "expected while statement");

    auto* whileStmt =
        static_cast<WhileStmt*>(function->body->statements[1]);

    require(whileStmt->condition->kind == ExprKind::Binary,
            "expected while condition");

    require(whileStmt->body != nullptr,
            "expected while body");

    require(whileStmt->body->statements.size() == 1,
            "expected one statement in while body");
}

void testElseIf() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        R"(
            fn test(x: i64) -> i64 {
                if (x > 10) {
                    return 2;
                } else if (x > 5) {
                    return 1;
                } else {
                    return 0;
                }
            }
        )"
    );

    auto* function =
        static_cast<FunctionDecl*>(unit.declarations[0]);

    auto* firstIf =
        static_cast<IfStmt*>(function->body->statements[0]);

    require(firstIf->elseBranch != nullptr,
            "expected else branch");

    require(firstIf->elseBranch->kind == StmtKind::If,
            "expected else-if to be represented as nested IfStmt");
}

void runTest(std::string_view name, void (*test)()) {
    try {
        test();
        std::cout << "[PASS] " << name << '\n';
    }
    catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << name
                  << ": " << exception.what()
                  << '\n';

        throw;
    }
}

void printIndent(int indent) {
    for (int i = 0; i < indent; ++i) {
        std::cout << "  ";
    }
}

const char* binaryOpName(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add:         return "+";
        case BinaryOp::Substract:   return "-";
        case BinaryOp::Multiply:    return "*";
        case BinaryOp::Divide:      return "/";
        case BinaryOp::Remainder:   return "%";
        case BinaryOp::Equal:       return "==";
        case BinaryOp::NotEqual:    return "!=";
        case BinaryOp::Less:        return "<";
        case BinaryOp::LessEqual:   return "<=";
        case BinaryOp::Greater:     return ">";
        case BinaryOp::GreaterEqual:return ">=";
        case BinaryOp::LogicalAnd:  return "&&";
        case BinaryOp::LogicalOr:   return "||";
    }

    return "?";
}

const char* unaryOpName(UnaryOp op) {
    switch (op) {
        case UnaryOp::Negate:
            return "-";

        case UnaryOp::LogicalNot:
            return "!";
    }

    return "?";
}

void printExpr(
    const Expr* expr,
    const SourceManager& sourceManager,
    int indent
) {
    printIndent(indent);

    switch (expr->kind) {
        case ExprKind::IntegerLiteral: {
            const auto* integer =
                static_cast<const IntegerLiteralExpr*>(expr);

            std::cout << "IntegerLiteral(" << integer->value << ")\n";
            break;
        }

        case ExprKind::BoolLiteral: {
            const auto* boolean =
                static_cast<const BoolLiteralExpr*>(expr);

            std::cout << "BoolLiteral("
                      << (boolean->value ? "true" : "false")
                      << ")\n";

            break;
        }

        case ExprKind::Name: {
            std::cout << "Name("
                      << sourceManager.getText(expr->span)
                      << ")\n";

            break;
        }

        case ExprKind::Unary: {
            const auto* unary =
                static_cast<const UnaryExpr*>(expr);

            std::cout << "UnaryExpr("
                      << unaryOpName(unary->op)
                      << ")\n";

            printExpr(
                unary->operand,
                sourceManager,
                indent + 1
            );

            break;
        }

        case ExprKind::Binary: {
            const auto* binary =
                static_cast<const BinaryExpr*>(expr);

            std::cout << "BinaryExpr("
                      << binaryOpName(binary->op)
                      << ")\n";

            printExpr(
                binary->left,
                sourceManager,
                indent + 1
            );

            printExpr(
                binary->right,
                sourceManager,
                indent + 1
            );

            break;
        }

        case ExprKind::Call: {
            const auto* call =
                static_cast<const CallExpr*>(expr);

            std::cout << "CallExpr\n";

            printIndent(indent + 1);
            std::cout << "Callee:\n";

            printExpr(
                call->callee,
                sourceManager,
                indent + 2
            );

            printIndent(indent + 1);
            std::cout << "Arguments:\n";

            for (const Expr* argument : call->arguments) {
                printExpr(
                    argument,
                    sourceManager,
                    indent + 2
                );
            }

            break;
        }
    }
}

void printStmt(
    const Stmt* stmt,
    const SourceManager& sourceManager,
    int indent
);

void printDecl(
    const Decl* decl,
    const SourceManager& sourceManager,
    int indent
) {
    printIndent(indent);

    switch (decl->kind) {
        case DeclKind::Function: {
            const auto* function =
                static_cast<const FunctionDecl*>(decl);

            std::cout << "FunctionDecl("
                      << sourceManager.getText(function->nameSpan)
                      << ")\n";

            printIndent(indent + 1);
            std::cout << "Parameters:\n";

            for (const ParamDecl* parameter : function->parameters) {
                printIndent(indent + 2);

                std::cout << "ParamDecl("
                          << sourceManager.getText(parameter->nameSpan)
                          << ": "
                          << sourceManager.getText(parameter->type->span)
                          << ")\n";
            }

            printIndent(indent + 1);
            std::cout << "ReturnType("
                      << sourceManager.getText(function->returnType->span)
                      << ")\n";

            printIndent(indent + 1);
            std::cout << "Body:\n";

            printStmt(
                function->body,
                sourceManager,
                indent + 2
            );

            break;
        }

        case DeclKind::Variable: {
            const auto* variable =
                static_cast<const VarDecl*>(decl);

            std::cout << "VarDecl("
                      << sourceManager.getText(variable->nameSpan)
                      << ", "
                      << (variable->isMutable ? "mutable" : "const")
                      << ")\n";

            printIndent(indent + 1);
            std::cout << "Type("
                      << sourceManager.getText(variable->type->span)
                      << ")\n";

            printIndent(indent + 1);
            std::cout << "Initializer:\n";

            printExpr(
                variable->initializer,
                sourceManager,
                indent + 2
            );

            break;
        }

        case DeclKind::Parameter: {
            const auto* parameter =
                static_cast<const ParamDecl*>(decl);

            std::cout << "ParamDecl("
                      << sourceManager.getText(parameter->nameSpan)
                      << ": "
                      << sourceManager.getText(parameter->type->span)
                      << ")\n";

            break;
        }
    }
}

void printStmt(
    const Stmt* stmt,
    const SourceManager& sourceManager,
    int indent
) {
    printIndent(indent);

    switch (stmt->kind) {
        case StmtKind::Block: {
            const auto* block =
                static_cast<const BlockStmt*>(stmt);

            std::cout << "BlockStmt\n";

            for (const Stmt* child : block->statements) {
                printStmt(
                    child,
                    sourceManager,
                    indent + 1
                );
            }

            break;
        }

        case StmtKind::Return: {
            const auto* returnStmt =
                static_cast<const ReturnStmt*>(stmt);

            std::cout << "ReturnStmt\n";

            if (returnStmt->value != nullptr) {
                printExpr(
                    returnStmt->value,
                    sourceManager,
                    indent + 1
                );
            }

            break;
        }

        case StmtKind::Expression: {
            const auto* expressionStmt =
                static_cast<const ExpressionStmt*>(stmt);

            std::cout << "ExpressionStmt\n";

            printExpr(
                expressionStmt->expression,
                sourceManager,
                indent + 1
            );

            break;
        }

        case StmtKind::Assignment: {
            const auto* assignment =
                static_cast<const AssignmentStmt*>(stmt);

            std::cout << "AssignmentStmt\n";

            printIndent(indent + 1);
            std::cout << "Target:\n";

            printExpr(
                assignment->target,
                sourceManager,
                indent + 2
            );

            printIndent(indent + 1);
            std::cout << "Value:\n";

            printExpr(
                assignment->value,
                sourceManager,
                indent + 2
            );

            break;
        }

        case StmtKind::Declaration: {
            const auto* declarationStmt =
                static_cast<const DeclStmt*>(stmt);

            std::cout << "DeclStmt\n";

            printDecl(
                declarationStmt->declaration,
                sourceManager,
                indent + 1
            );

            break;
        }

        case StmtKind::If: {
            const auto* ifStmt =
                static_cast<const IfStmt*>(stmt);

            std::cout << "IfStmt\n";

            printIndent(indent + 1);
            std::cout << "Condition:\n";

            printExpr(
                ifStmt->condition,
                sourceManager,
                indent + 2
            );

            printIndent(indent + 1);
            std::cout << "Then:\n";

            printStmt(
                ifStmt->thenBranch,
                sourceManager,
                indent + 2
            );

            if (ifStmt->elseBranch != nullptr) {
                printIndent(indent + 1);
                std::cout << "Else:\n";

                printStmt(
                    ifStmt->elseBranch,
                    sourceManager,
                    indent + 2
                );
            }

            break;
        }

        case StmtKind::While: {
            const auto* whileStmt =
                static_cast<const WhileStmt*>(stmt);

            std::cout << "WhileStmt\n";

            printIndent(indent + 1);
            std::cout << "Condition:\n";

            printExpr(
                whileStmt->condition,
                sourceManager,
                indent + 2
            );

            printIndent(indent + 1);
            std::cout << "Body:\n";

            printStmt(
                whileStmt->body,
                sourceManager,
                indent + 2
            );

            break;
        }
    }
}

void printTree(
    const TranslationUnit& unit,
    const SourceManager& sourceManager
) {
    std::cout << "TranslationUnit\n";

    for (const Decl* declaration : unit.declarations) {
        printDecl(
            declaration,
            sourceManager,
            1
        );
    }
}

void testPrintTree() {
    SourceManager sourceManager;
    AstArena arena;

    TranslationUnit unit = parseSource(
        sourceManager,
        arena,
        R"(
            fn main(x: i64) -> i64 {
                let y: i64 = x + 2 * 3;

                if (y > 10) {
                    return add(y, 1);
                } else {
                    return y;
                }
            }
        )"
    );

    printTree(unit, sourceManager);
}

int main() {
    try {
        runTest("simple function", testSimpleFunction);
        runTest("operator precedence", testOperatorPrecedence);
        runTest("left associativity", testLeftAssociativity);
        runTest("function call", testFunctionCall);
        runTest("declarations and assignment", testDeclarationsAndAssignment);
        runTest("if else", testIfElse);
        runTest("while", testWhile);
        runTest("else if", testElseIf);
        runTest("print tree", testPrintTree);

        std::cout << "All parser tests passed.\n";
        return 0;
    }
    catch (...) {
        return 1;
    }
}