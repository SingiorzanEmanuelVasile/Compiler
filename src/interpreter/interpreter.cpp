#include "interpreter.h"
#include "runtime_evironment.h"

#include <vector>
#include <unordered_map>

#include <stdexcept>

namespace compiler {
    RuntimeValue Interpreter::evalExpr(Expr* expr, RuntimeEnvironment& environment) {
        switch (expr->kind) {
            case ExprKind::IntegerLiteral: {
                auto* integer = static_cast<IntegerLiteralExpr*>(expr);

                return RuntimeValue(integer->value);
            }

            case ExprKind::BoolLiteral: {
                auto* boolean = static_cast<BoolLiteralExpr*>(expr);

                return RuntimeValue(boolean->value);
            }

            case ExprKind::Name: {
                auto* nameExpr = static_cast<NameExpr*>(expr);

                return environment.get(nameExpr->symbol);
            }

            case ExprKind::Unary: {
                auto* unary = static_cast<UnaryExpr*>(expr);

                RuntimeValue operand = evalExpr(unary->operand, environment);

                switch (unary->op) {
                    case UnaryOp::Negate: {
                        return RuntimeValue(-operand.asI64());
                    }
                    case UnaryOp::LogicalNot:
                        return RuntimeValue(!operand.asBool());
                }
                throw std::runtime_error("unknown unary operator");
            }

            case ExprKind::Binary: {
                auto* binary = static_cast<BinaryExpr*>(expr);

                RuntimeValue left = evalExpr(binary->left, environment);

                switch (binary->op) {
                    case BinaryOp::LogicalAnd: {
                        if (!left.asBool()) {
                            return RuntimeValue(false);
                        }

                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(right.asBool());
                    }

                    case BinaryOp::LogicalOr: {
                        if (left.asBool()) {
                            return RuntimeValue(true);
                        }

                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(right.asBool());
                    }

                    case BinaryOp::Add: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() + right.asI64());
                    }

                    case BinaryOp::Substract: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() - right.asI64());
                    }

                    case BinaryOp::Multiply: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() * right.asI64());
                    }

                    case BinaryOp::Divide: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        if (right.asI64() == 0) {
                            throw std::runtime_error("division by zero");
                        }

                        return RuntimeValue(left.asI64() / right.asI64());
                    }

                    case BinaryOp::Remainder: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        if (right.asI64() == 0) {
                            throw std::runtime_error("remainder by zero");
                        }

                        return RuntimeValue(left.asI64() % right.asI64());
                    }

                    case BinaryOp::Less: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() < right.asI64());
                    }

                    case BinaryOp::LessEqual: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() <= right.asI64());
                    }

                    case BinaryOp::Greater: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() > right.asI64());
                    }

                    case BinaryOp::GreaterEqual: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() >= right.asI64());
                    }

                    case BinaryOp::Equal: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        if (left.isI64()) {
                            return RuntimeValue(left.asI64() == right.asI64());
                        }

                        return RuntimeValue(left.asBool() == right.asBool());
                    }

                    case BinaryOp::NotEqual: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        if (left.isI64()) {
                            return RuntimeValue(left.asI64() != right.asI64());
                        }

                        return RuntimeValue(left.asBool() != right.asBool());
                    }
                }
                throw std::runtime_error("unknown binary operator");
            }

            case ExprKind::Call: {
                auto* functionCall = static_cast<CallExpr*>(expr);

                auto* call = static_cast<NameExpr*>(functionCall->callee);

                auto* function = static_cast<FunctionSymbol*>(call->symbol);

                std::vector<RuntimeValue> arguments;

                for (Expr* args : functionCall->arguments) {
                    arguments.push_back(evalExpr(args, environment));
                }

                return callFunction(function, arguments);
            }

            default:
                throw std::runtime_error("unsupported expression in interpreter");
        }
    }

    std::optional<RuntimeValue> Interpreter::execStatement(Stmt* statement, RuntimeEnvironment& environment) {
        switch (statement->kind) {
            case StmtKind::Return: {
                auto* returnStmt = static_cast<ReturnStmt*>(statement);

                if (returnStmt->value == nullptr) {
                    return RuntimeValue();
                }

                return evalExpr(returnStmt->value, environment);
            }

            case StmtKind::Declaration: {
                auto* declStmt = static_cast<DeclStmt*>(statement);

                auto* declValue = static_cast<VarDecl*>(declStmt->declaration);

                RuntimeValue value = evalExpr(declValue->initializer, environment);

                environment.define(declValue->symbol, std::move(value));

                return std::nullopt;
            }

            case StmtKind::Assignment: {
                auto* assignmentStmt = static_cast<AssignmentStmt*>(statement);

                auto* target = static_cast<NameExpr*>(assignmentStmt->target);

                RuntimeValue value = evalExpr(assignmentStmt->value,environment);

                environment.assign(target->symbol, std::move(value));

                return std::nullopt;
            }

            case StmtKind::Expression: {
                auto* expressionStmt = static_cast<ExpressionStmt*>(statement);

                evalExpr(expressionStmt->expression, environment);

                return std::nullopt;
            }

            case StmtKind::If: {
                auto* ifStmt = static_cast<IfStmt*>(statement);

                RuntimeValue condition = evalExpr(ifStmt->condition, environment);

                if (condition.asBool()) {
                    return execStatement(ifStmt->thenBranch, environment);
                }

                if (ifStmt->elseBranch != nullptr) {
                    return execStatement(
                        ifStmt->elseBranch,
                        environment
                    );
                }

                return std::nullopt;
            }

            case StmtKind::While: {
                auto* whileStmt = static_cast<WhileStmt*>(statement);

                while (evalExpr(whileStmt->condition,environment).asBool()) {
                    std::optional<RuntimeValue> result = execStatement(whileStmt->body,environment);

                    if (result.has_value()) {
                        return result;
                    }
                }

                return std::nullopt;
            }

            case StmtKind::Block: {
                auto* block = static_cast<BlockStmt*>(statement);

                RuntimeEnvironment childEnvironment(&environment);

                return execBlock(block,childEnvironment);
            }
        }

        throw std::runtime_error("unknown statement kind");
    }

    std::optional<RuntimeValue> Interpreter::execBlock(BlockStmt* block, RuntimeEnvironment& environment) {
        for (Stmt* statements : block->statements) {
            std::optional<RuntimeValue> result = execStatement(statements, environment);

            if (result.has_value()) {
                return result;
            }
        }

        return std::nullopt;
    }

    Interpreter::Interpreter(TranslationUnit& unit) {
        for (Decl* declaration : unit.declarations) {
            auto* functionDecl = static_cast<FunctionDecl*>(declaration);

            auto* functionSymbol = static_cast<FunctionSymbol*>(functionDecl->symbol);

            functions_.emplace(functionSymbol,functionDecl);
        }
    }

    RuntimeValue Interpreter::callFunction(FunctionSymbol* function, const std::vector<RuntimeValue>& arguments) {
        auto iterator = functions_.find(function);

        if (iterator == functions_.end()) {
            throw std::runtime_error("function declaration not found");
        }

        FunctionDecl* functionDecl = iterator->second;

        RuntimeEnvironment environment;

        for (std::size_t i = 0; i < functionDecl->parameters.size(); i++) {
            ParamDecl* parameterDecl = functionDecl->parameters[i];

            environment.define(parameterDecl->symbol, arguments[i]);
        }

        std::optional<RuntimeValue> result = execBlock(functionDecl->body,environment);

        if (result.has_value()) {
            return *result;
        }

        if (function->returnType->kind != TypeKind::Void) {
            throw std::runtime_error("non-void function reached end without return");
        }

        return RuntimeValue();
    }

    RuntimeValue Interpreter::run(FunctionDecl* entry) {
        auto* function = static_cast<FunctionSymbol*>(entry->symbol);

        std::vector<RuntimeValue> arguments;

        return callFunction(function, arguments);
    }
}