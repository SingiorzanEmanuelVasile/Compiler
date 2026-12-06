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

                switch (unary->op) {
                    case UnaryOp::Negate: {
                        return RuntimeValue(-evalExpr(unary->operand, environment).asI64());
                    }
                    case UnaryOp::LogicalNot:
                        return RuntimeValue(!evalExpr(unary->operand, environment).asBool());

                    case UnaryOp::BitwiseNot:
                        return RuntimeValue(~evalExpr(unary->operand, environment).asI64());

                    case UnaryOp::AddressOf:
                        return RuntimeValue(evalLValue(unary->operand, environment));

                    case UnaryOp::Dereference:
                        return *evalLValue(unary, environment);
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

                        if (left.isPointer()) {
                            return RuntimeValue(left.asPointer() == right.asPointer());
                        }

                        return RuntimeValue(left.asBool() == right.asBool());
                    }

                    case BinaryOp::NotEqual: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        if (left.isI64()) {
                            return RuntimeValue(left.asI64() != right.asI64());
                        }

                        if (left.isPointer()) {
                            return RuntimeValue(left.asPointer() != right.asPointer());
                        }

                        return RuntimeValue(left.asBool() != right.asBool());
                    }

                    case BinaryOp::BitwiseAnd: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() & right.asI64());
                    }

                    case BinaryOp::BitwiseOr: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() | right.asI64());
                    }

                    case BinaryOp::BitwiseXor: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() ^ right.asI64());
                    }

                    case BinaryOp::ShiftLeft: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() << (right.asI64() & 63));
                    }

                    case BinaryOp::ShiftRight: {
                        RuntimeValue right = evalExpr(binary->right, environment);

                        return RuntimeValue(left.asI64() >> (right.asI64() & 63));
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

            case ExprKind::ArrayInitializer: {
                const ArrayInitializerExpr* initializer = static_cast<ArrayInitializerExpr*>(expr);

                std::vector<RuntimeValue> elements;
                elements.reserve(initializer->elements.size());

                for (Expr* element : initializer->elements) {
                    elements.push_back(evalExpr(element, environment));
                }

                return RuntimeValue(std::move(elements));
            }

            case ExprKind::Index: {
                return *evalLValue(expr, environment);
            }

            default:
                throw std::runtime_error("unsupported expression in interpreter");
        }
    }

    ExecutionResult Interpreter::execStatement(Stmt* statement, RuntimeEnvironment& environment) {
        switch (statement->kind) {
            case StmtKind::Return: {
                auto* returnStmt = static_cast<ReturnStmt*>(statement);

                if (returnStmt->value == nullptr) {
                    return ExecutionResult{ExecutionKind::Return, RuntimeValue{}};
                }

                return ExecutionResult{ExecutionKind::Return, evalExpr(returnStmt->value, environment)};
            }

            case StmtKind::Declaration: {
                auto* declStmt = static_cast<DeclStmt*>(statement);
                auto* declValue = static_cast<VarDecl*>(declStmt->declaration);

                environment.define(declValue->symbol, evalExpr(declValue->initializer, environment));

                return ExecutionResult{ExecutionKind::Normal};
            }

            case StmtKind::Assignment: {
                auto* assignmentStmt = static_cast<AssignmentStmt*>(statement);
                RuntimeValue value = evalExpr(assignmentStmt->value, environment);
                RuntimeValue* target = evalLValue(assignmentStmt->target, environment);

                *target = value;

                return ExecutionResult{ExecutionKind::Normal};
            }

            case StmtKind::Expression: {
                auto* expressionStmt = static_cast<ExpressionStmt*>(statement);

                evalExpr(expressionStmt->expression, environment);

                return ExecutionResult{ExecutionKind::Normal};
            }

            case StmtKind::If: {
                auto* ifStmt = static_cast<IfStmt*>(statement);

                RuntimeValue condition = evalExpr(ifStmt->condition, environment);

                if (condition.asBool()) {
                    return execStatement(ifStmt->thenBranch, environment);
                }

                if (ifStmt->elseBranch != nullptr) {
                    return execStatement(ifStmt->elseBranch, environment);
                }

                return ExecutionResult{ExecutionKind::Normal};
            }

            case StmtKind::While: {
                auto* whileStmt = static_cast<WhileStmt*>(statement);

                while (evalExpr(whileStmt->condition,environment).asBool()) {
                    ExecutionResult result = execStatement(whileStmt->body,environment);

                    if (result.kind == ExecutionKind::Return) {
                        return result;
                    }

                    if (result.kind == ExecutionKind::Break) {
                        break;
                    }
                }

                return ExecutionResult{ExecutionKind::Normal};
            }

            case StmtKind::For: {
                auto* forStmt = static_cast<ForStmt*>(statement);

                RuntimeEnvironment forEnvironment(&environment);

                execStatement(forStmt->initializer, forEnvironment);

                while (evalExpr((forStmt->condition), forEnvironment).asBool()) {
                    ExecutionResult result = execStatement(forStmt->body, forEnvironment);

                    if (result.kind == ExecutionKind::Return) {
                        return result;
                    }

                    if (result.kind == ExecutionKind::Break) {
                        break;
                    }
                    execStatement(forStmt->increment, forEnvironment);
                }

                return ExecutionResult{ExecutionKind::Normal};
            }

            case StmtKind::Break: {
                return ExecutionResult{ExecutionKind::Break};
            }

            case StmtKind::Continue: {
                return ExecutionResult{ExecutionKind::Continue};
            }

            case StmtKind::Block: {
                auto* block = static_cast<BlockStmt*>(statement);

                RuntimeEnvironment childEnvironment(&environment);

                return execBlock(block,childEnvironment);
            }
        }

        throw std::runtime_error("unknown statement kind");
    }

    ExecutionResult Interpreter::execBlock(BlockStmt* block, RuntimeEnvironment& environment) {
        for (Stmt* statements : block->statements) {
            ExecutionResult result = execStatement(statements, environment);

            if (result.kind != ExecutionKind::Normal) {
                return result;
            }
        }

        return ExecutionResult{ExecutionKind::Normal};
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

        FunctionDecl* functionDecl = iterator->second;

        RuntimeEnvironment environment;

        for (std::size_t i = 0; i < functionDecl->parameters.size(); i++) {
            ParamDecl* parameterDecl = functionDecl->parameters[i];

            environment.define(parameterDecl->symbol, arguments[i]);
        }

        ExecutionResult result = execBlock(functionDecl->body,environment);

        if (result.kind == ExecutionKind::Return) {
            return result.value;
        }

        if (function->returnType->kind != TypeKind::Void) {
            throw std::runtime_error("non-void function reached end without return");
        }

        return RuntimeValue();
    }

    RuntimeValue* Interpreter::evalLValue(Expr* expr, RuntimeEnvironment& environment) {
        if (expr->kind == ExprKind::Name) {
            NameExpr* name = static_cast<NameExpr*>(expr);

            return environment.getLocation(name->symbol);
        }

        if (expr->kind == ExprKind::Unary) {
            UnaryExpr* unary = static_cast<UnaryExpr*>(expr);

            if (unary->op == UnaryOp::Dereference) {
                RuntimeValue pointer = evalExpr(unary->operand, environment);

                return pointer.asPointer();
            }
        }

        if (expr->kind == ExprKind::Index) {
            IndexExpr* index = static_cast<IndexExpr*>(expr);

            RuntimeValue* base = evalLValue(index->base, environment);
            std::int64_t position = evalExpr(index->index, environment).asI64();

            return &base->asArray()[position];
        }
    }

    RuntimeValue Interpreter::run(FunctionDecl* entry) {
        auto* function = static_cast<FunctionSymbol*>(entry->symbol);

        std::vector<RuntimeValue> arguments;

        return callFunction(function, arguments);
    }
}