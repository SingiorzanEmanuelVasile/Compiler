#include "sema.h"

#include <stdexcept>
#include <string_view>
#include <string>

namespace compiler {
    const Type* Sema::resolveType(const TypeSyntax* typeSyntax) const {
        std::string_view name = sourceManager_.getText(typeSyntax->span);

        if (name == "i64") {
            return typeContext_.getI64Type();
        }

        if (name == "bool") {
            return typeContext_.getBoolType();
        }

        if (name == "void") {
            return typeContext_.getVoidType();
        }

        throw std::runtime_error("unknown type");
    }

    void Sema::declareFunction(FunctionDecl* functionDecl) {
        const Type* returnType = resolveType(functionDecl->returnType);

        std::vector<ParameterSymbol*> parameters;

        for (ParamDecl* parameterDecl : functionDecl->parameters) {
            auto* parameterSymbol = arena_.make<ParameterSymbol>(parameterDecl->nameSpan, resolveType(parameterDecl->type));

            parameterDecl->symbol = parameterSymbol;
            parameters.push_back(parameterSymbol);
        }

        FunctionSymbol* functionSymbol = arena_.make<FunctionSymbol>(functionDecl->nameSpan, std::move(parameters), returnType);

        std::string name(sourceManager_.getText(functionDecl->nameSpan));

        functionDecl->symbol = functionSymbol;

        if (!globalScope_.declare(name, functionSymbol)) {
            throw std::runtime_error("function already declared");
        }
    }

    const Type* Sema::analyzeExpr(Expr* expr, const Scope& scope) {
        switch ((*expr).kind) {
            case ExprKind::IntegerLiteral:
                expr->type = typeContext_.getI64Type();
                return expr->type;
            case ExprKind::BoolLiteral:
                expr->type = typeContext_.getBoolType();
                return expr->type;

            case ExprKind::Unary: {
                UnaryExpr* unary = static_cast<UnaryExpr*>(expr);

                const Type* operandType = analyzeExpr(unary->operand, scope);

                if (unary->op == UnaryOp::Negate) {
                    if (operandType != typeContext_.getI64Type()) {
                        throw std::runtime_error("unary '-' requires i64");
                    }
                    expr->type = typeContext_.getI64Type();
                    return expr->type;
                }

                if (unary->op == UnaryOp::LogicalNot) {
                    if (operandType != typeContext_.getBoolType()) {
                        throw std::runtime_error("unary '!' requires bool");
                    }

                    expr->type = typeContext_.getBoolType();
                    return expr->type;
                }

                throw std::runtime_error("unknown unary operator");
            }

            case ExprKind::Binary: {
                BinaryExpr* binary = static_cast<BinaryExpr*>(expr);

                const Type* leftType = analyzeExpr(binary->left, scope);
                const Type* rightType = analyzeExpr(binary->right, scope);

                switch (binary->op) {
                    case BinaryOp::Add:
                    case BinaryOp::Substract:
                    case BinaryOp::Multiply:
                    case BinaryOp::Divide:
                    case BinaryOp::Remainder:
                        if (leftType != typeContext_.getI64Type() || rightType != typeContext_.getI64Type()) {
                            throw std::runtime_error("arithmetic operators require i64 operands");
                        }

                        expr->type = typeContext_.getI64Type();
                        return expr->type;

                    case BinaryOp::Less:
                    case BinaryOp::LessEqual:
                    case BinaryOp::Greater:
                    case BinaryOp::GreaterEqual:
                        if (leftType != typeContext_.getI64Type() || rightType != typeContext_.getI64Type()) {
                            throw std::runtime_error("relational operators require i64 operands");
                        }

                        expr->type = typeContext_.getBoolType();
                        return expr->type;

                    case BinaryOp::Equal:
                    case BinaryOp::NotEqual:
                        if (leftType != rightType) {
                            throw std::runtime_error("equality operands must have the same type");
                        }

                        if (leftType != typeContext_.getI64Type() && leftType != typeContext_.getBoolType()) {
                            throw std::runtime_error("type cannot be compared for equality");
                        }

                        expr->type = typeContext_.getBoolType();
                        return expr->type;

                    case BinaryOp::LogicalAnd:
                    case BinaryOp::LogicalOr:
                        if (leftType != typeContext_.getBoolType() || rightType != typeContext_.getBoolType()) {
                            throw std::runtime_error("logical operators require bool operands");
                        }

                        expr->type = typeContext_.getBoolType();
                        return expr->type;
                }
                throw std::runtime_error("unknown binary operator");
            }

            case ExprKind::Name: {
                NameExpr* nameExpr = static_cast<NameExpr*>(expr);

                std::string name(sourceManager_.getText(nameExpr->span));

                Symbol* symbol = scope.lookup(name);

                if (symbol == nullptr) {
                    throw std::runtime_error("unknown name");
                }

                nameExpr->symbol = symbol;

                switch (symbol->kind) {
                    case SymbolKind::Variable:
                        expr->type = static_cast<VariableSymbol*>(symbol)->type;
                        return expr->type;

                    case SymbolKind::Parameter:
                        expr->type = static_cast<ParameterSymbol*>(symbol)->type;
                        return expr->type;

                    case SymbolKind::Function:
                        throw std::runtime_error("function cannot be used as a value");

                }
                throw std::runtime_error("unknown symbol kind");
            }

            case ExprKind::Call: {
                CallExpr* call = static_cast<CallExpr*>(expr);

                if (call->callee->kind != ExprKind::Name) {
                    throw std::runtime_error("callee must be a function name");
                }

                NameExpr* calleeName = static_cast<NameExpr*>(call->callee);


                Symbol* symbol = scope.lookup(std::string (sourceManager_.getText(calleeName->span)));

                if (symbol == nullptr) {
                    throw std::runtime_error("unknown function");
                }

                if (symbol->kind != SymbolKind::Function) {
                    throw std::runtime_error("called object is not a function");
                }

                FunctionSymbol* function = static_cast<FunctionSymbol*>(symbol);
                calleeName->symbol = function;

                if (call->arguments.size() != function->parameters.size()) {
                    throw std::runtime_error("wrong number of arguments");
                }

                for (std::size_t i = 0; i < call->arguments.size(); i++) {
                    const Type* argumentType = analyzeExpr(call->arguments[i], scope);

                    const Type* parameterType = function->parameters[i]->type;

                    if (argumentType != parameterType) {
                        throw std::runtime_error("argument type does not match parameter type");
                    }
                }

                expr->type = function->returnType;
                return expr->type;
            }

            default:
                throw std::runtime_error("unsuported expression");
        }
    }

    void Sema::analyzeStatement(Stmt* statement, Scope& scope, const Type* returnType) {
        switch (statement->kind) {
            case StmtKind::Return: {
                ReturnStmt* returnStmt = static_cast<ReturnStmt*>(statement);

                if (returnStmt->value == nullptr) {
                    if (returnType != typeContext_.getVoidType()) {
                        throw std::runtime_error("Non-void function must return a value");
                    }

                    return;
                }

                if (returnType == typeContext_.getVoidType()) {
                    throw std::runtime_error("Void function cannot return a value");
                }

                if (analyzeExpr(returnStmt->value, scope) != returnType) {
                    throw std::runtime_error("return type does not match function return type");
                }

                return;
            }

            case StmtKind::Declaration: {
                DeclStmt* declStmt = static_cast<DeclStmt*>(statement);

                if (declStmt->declaration->kind != DeclKind::Variable) {
                    throw std::runtime_error("invalid local declaration");
                }

                VarDecl* variableDecl = static_cast<VarDecl*>(declStmt->declaration);

                const Type* declType = resolveType(variableDecl->type);
                const Type* initializerType = analyzeExpr(variableDecl->initializer, scope);

                if (declType != initializerType) {
                    throw std::runtime_error("initializer type does not match variable type");
                }

                VariableSymbol* variableSymbol = arena_.make<VariableSymbol>(variableDecl->nameSpan, declType, variableDecl->isMutable);

                variableDecl->symbol = variableSymbol;

                if (!scope.declare(std::string (sourceManager_.getText(variableDecl->nameSpan)), variableSymbol)) {
                    throw std::runtime_error("Already declared");
                }

                return;
            }

            case StmtKind::Assignment: {
                AssignmentStmt* assigment = static_cast<AssignmentStmt*>(statement);

                if (assigment->target->kind != ExprKind::Name) {
                    throw std::runtime_error("Assignment target must be a name");
                }

                NameExpr* targetName = static_cast<NameExpr*>(assigment->target);
                const Type* targetType = analyzeExpr(targetName, scope);

                if (targetName->symbol->kind != SymbolKind::Variable) {
                    throw std::runtime_error("assignment target must be a variable");
                }

                const Type* valueType = analyzeExpr(assigment->value, scope);
                if (targetType != valueType) {
                    throw std::runtime_error("assignment types do not match");
                }

                VariableSymbol* variableSymbol = static_cast<VariableSymbol*>(targetName->symbol);

                if (!variableSymbol->isMutable) {
                    throw std::runtime_error("cannot assign to immutable variable");
                }

                return;
            }

            case StmtKind::Expression: {
                ExpressionStmt* expressionStmt = static_cast<ExpressionStmt*>(statement);

                analyzeExpr(expressionStmt->expression, scope);
                return;
            }

            case StmtKind::If: {
                IfStmt* ifStmt = static_cast<IfStmt*>(statement);

                const Type* conditionType = analyzeExpr(ifStmt->condition, scope);

                if (conditionType != typeContext_.getBoolType()) {
                    throw std::runtime_error("if condition must be bool");
                }

                analyzeStatement(ifStmt->thenBranch, scope, returnType);

                if (ifStmt->elseBranch != nullptr) {
                    analyzeStatement(ifStmt->elseBranch, scope, returnType);
                }

                return;
            }

            case StmtKind::While: {
                auto* whileStmt = static_cast<WhileStmt*>(statement);

                const Type* conditionType = analyzeExpr(whileStmt->condition, scope);

                if (conditionType != typeContext_.getBoolType()) {
                    throw std::runtime_error("while condition must be bool");
                }

                analyzeStatement(whileStmt->body, scope, returnType);
                return;
            }

            case StmtKind::Block: {
                Scope childScope(&scope);

                analyzeBlock(static_cast<BlockStmt*>(statement), childScope, returnType);

                return;
            }
        }

        throw std::runtime_error("unknown statement kind");
    }

    void Sema::analyzeBlock(BlockStmt* blockStmt, Scope& scope, const Type* returnType) {
        for (Stmt* statement : blockStmt->statements) {
            analyzeStatement(statement, scope, returnType);
        }
    }

    void Sema::analyzeFunction(FunctionDecl* functionDecl) {
        auto* functionSymbol = static_cast<FunctionSymbol*>(functionDecl->symbol);

        Scope functionScope(&globalScope_);

        for (ParamDecl* parameters : functionDecl->parameters) {
            std:: string name(sourceManager_.getText(parameters->nameSpan));

            auto* parameterSymbol = static_cast<ParameterSymbol*>(parameters->symbol);

            if (!functionScope.declare(name, parameterSymbol)) {
                throw std::runtime_error("Don't repeat parameters");
            }
        }

        analyzeBlock(functionDecl->body, functionScope, functionSymbol->returnType);
    }

    void Sema::analyze(TranslationUnit& unit) {
        for (Decl* declaration : unit.declarations) {
            if (declaration->kind != DeclKind::Function) {
                throw std::runtime_error("only functions are allowed at top level");
            }

            auto* functionDecl = static_cast<FunctionDecl*>(declaration);

            declareFunction(functionDecl);
        }

        for (Decl* declaration : unit.declarations) {
            auto* functionDecl = static_cast<FunctionDecl*>(declaration);

            analyzeFunction(functionDecl);
        }
    }
}