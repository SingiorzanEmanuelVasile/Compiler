#include "sema.h"

#include <stdexcept>
#include <string_view>
#include <string>

namespace compiler {
    const Type* Sema::resolveType(const TypeSyntax* typeSyntax) const {
        if (typeSyntax->kind == TypeSyntaxKind::Name) {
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
        }else if (typeSyntax->kind == TypeSyntaxKind::Pointer) {
            const PointerTypeSyntax* pointer = static_cast<const PointerTypeSyntax*>(typeSyntax);
            const Type* pointee = resolveType(pointer->pointee);

            if (pointee == typeContext_.getVoidType()) {
                throw std::runtime_error("pointer to void is not supported");
            }

            return typeContext_.getPointerType(pointee);
        }else if (typeSyntax->kind == TypeSyntaxKind::Array) {
            const ArrayTypeSyntax* array = static_cast<const ArrayTypeSyntax*>(typeSyntax);
            const Type* elementType = resolveType(array->elementType);

            if (elementType == typeContext_.getVoidType()) {
                throw std::runtime_error("array of void is not supported");
            }
            if (array->elementCount == 0) {
                throw std::runtime_error("array size must be greater than zero");
            }

            return typeContext_.getArrayType(elementType, array->elementCount);
        }

        throw std::runtime_error("unknown type");
    }

    void Sema::declareFunction(FunctionDecl* functionDecl) {
        const Type* returnType = resolveType(functionDecl->returnType);

        if (returnType->kind == TypeKind::Array) {
            throw std::runtime_error("returning arrays by value is not supported");
        }

        std::vector<ParameterSymbol*> parameters;

        for (ParamDecl* parameterDecl : functionDecl->parameters) {
            const Type* parameterType = resolveType(parameterDecl->type);

            if (parameterType->kind == TypeKind::Array) {
                throw std::runtime_error("array parameters by value are not supported");
            }

            ParameterSymbol* parameterSymbol = arena_.make<ParameterSymbol>(parameterDecl->nameSpan, resolveType(parameterDecl->type));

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

    bool Sema::isModifiableLValue(const Expr* expr) const {
        if (expr->kind == ExprKind::Name) {
            const NameExpr* name = static_cast<const NameExpr*>(expr);

            if (name->symbol->kind != SymbolKind::Variable) {
                return false;
            }

            const VariableSymbol* variable = static_cast<const VariableSymbol*>(name->symbol);
            return variable->isMutable;
        }

        if (expr->kind == ExprKind::Unary) {
            const UnaryExpr* unary = static_cast<const UnaryExpr*>(expr);

            return unary->op == UnaryOp::Dereference;
        }

        if (expr->kind == ExprKind::Index) {
            const IndexExpr* index = static_cast<const IndexExpr*>(expr);

            return isModifiableLValue(index->base);
        }

        return false;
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

                if (unary->op == UnaryOp::BitwiseNot) {
                    if (operandType != typeContext_.getI64Type()) {
                        throw std::runtime_error("unary '~' requires i64");
                    }
                    expr->type = typeContext_.getI64Type();
                    return expr->type;
                }

                if (unary->op == UnaryOp::Dereference) {
                    if (operandType->kind != TypeKind::Pointer) {
                        throw std::runtime_error("unary '*' requires pointer");
                    }

                    expr->type = operandType->pointee;
                    return expr->type;
                }

                if (unary->op == UnaryOp::AddressOf) {
                    if (!isModifiableLValue(unary->operand)) {
                        throw std::runtime_error("unary '&' requires a modifiable lvalue");
                    }

                    expr->type = typeContext_.getPointerType(operandType);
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
                    case BinaryOp::BitwiseAnd:
                    case BinaryOp::BitwiseOr:
                    case BinaryOp::BitwiseXor:
                    case BinaryOp::ShiftLeft:
                    case BinaryOp::ShiftRight:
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

                        if (leftType != typeContext_.getI64Type() && leftType != typeContext_.getBoolType() && leftType->kind != TypeKind::Pointer) {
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

            case ExprKind::Index: {
                IndexExpr* index = static_cast<IndexExpr*>(expr);
                const Type* baseType = analyzeExpr(index->base, scope);
                const Type* indexType = analyzeExpr(index->index, scope);

                if (baseType->kind != TypeKind::Array) {
                    throw std::runtime_error("indexing requires an array");
                }
                if (indexType != typeContext_.getI64Type()) {
                    throw std::runtime_error("array index must be i64");
                }

                expr->type = baseType->elementType;
                return expr->type;
            }

            default:
                throw std::runtime_error("unsuported expression");
        }
    }

    void Sema::analyzeStatement(Stmt* statement, Scope& scope, const Type* returnType, bool inLoop) {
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

                if (declType->kind == TypeKind::Array) {
                    analyzeInitializer(variableDecl->initializer, declType, scope);
                }else {
                    if (variableDecl->initializer->kind == ExprKind::ArrayInitializer) {
                        throw std::runtime_error("unexpected array initializer");
                    }

                    const Type* initializerType = analyzeExpr(variableDecl->initializer, scope);
                    if (declType != initializerType) {
                        throw std::runtime_error("initializer type does not match variable type");
                    }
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
                const Type* targetType = analyzeExpr(assigment->target, scope);

                if (!isModifiableLValue(assigment->target)) {
                    throw std::runtime_error("assignment target must be a modifiable lvalue");
                }

                if (targetType->kind == TypeKind::Array) {
                    throw std::runtime_error("array assignment is not supported");
                }

                const Type* valueType = analyzeExpr(assigment->value, scope);
                if (targetType != valueType) {
                    throw std::runtime_error("assignment types do not match");
                }

                return;
            }

            case StmtKind::Expression: {
                ExpressionStmt* expressionStmt = static_cast<ExpressionStmt*>(statement);

                const Type* expressionType = analyzeExpr(expressionStmt->expression, scope);
                if (expressionType->kind == TypeKind::Array) {
                    throw std::runtime_error("array cannot be used as a standalone expression");
                }

                return;
            }

            case StmtKind::If: {
                IfStmt* ifStmt = static_cast<IfStmt*>(statement);

                const Type* conditionType = analyzeExpr(ifStmt->condition, scope);

                if (conditionType != typeContext_.getBoolType()) {
                    throw std::runtime_error("if condition must be bool");
                }

                analyzeStatement(ifStmt->thenBranch, scope, returnType, inLoop);

                if (ifStmt->elseBranch != nullptr) {
                    analyzeStatement(ifStmt->elseBranch, scope, returnType, inLoop);
                }

                return;
            }

            case StmtKind::While: {
                auto* whileStmt = static_cast<WhileStmt*>(statement);

                const Type* conditionType = analyzeExpr(whileStmt->condition, scope);

                if (conditionType != typeContext_.getBoolType()) {
                    throw std::runtime_error("while condition must be bool");
                }

                analyzeStatement(whileStmt->body, scope, returnType, true);
                return;
            }

            case StmtKind::Break: {
                if (!inLoop) {
                    throw std::runtime_error("break outside loop");
                }

                return;
            }

            case StmtKind::Continue: {
                if (!inLoop) {
                    throw std::runtime_error("continue outside loop");
                }

                return;
            }

            case StmtKind::For: {
                auto* forStmt = static_cast<ForStmt*>(statement);
                Scope forScope(&scope);

                analyzeStatement(forStmt->initializer, forScope, returnType, inLoop);

                const Type* conditionType = analyzeExpr(forStmt->condition, forScope);

                if (conditionType != typeContext_.getBoolType()) {
                    throw std::runtime_error("for condition must be bool");
                }

                analyzeStatement(forStmt->increment, forScope, returnType, inLoop);
                analyzeStatement(forStmt->body, forScope, returnType, true);

                return;
            }

            case StmtKind::Block: {
                Scope childScope(&scope);

                analyzeBlock(static_cast<BlockStmt*>(statement), childScope, returnType, inLoop);

                return;
            }
        }

        throw std::runtime_error("unknown statement kind");
    }

    void Sema::analyzeBlock(BlockStmt* blockStmt, Scope& scope, const Type* returnType, bool inLoop) {
        for (Stmt* statement : blockStmt->statements) {
            analyzeStatement(statement, scope, returnType, inLoop);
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

    void Sema::analyzeInitializer(Expr* expression, const Type* expectedType, Scope& scope) {
        if (expectedType->kind == TypeKind::Array) {
            if (expression->kind != ExprKind::ArrayInitializer) {
                throw std::runtime_error("array requires an array initializer");
            }

            ArrayInitializerExpr* initializer = static_cast<ArrayInitializerExpr*>(expression);
            if (initializer->elements.size() != expectedType->elementCount) {
                throw std::runtime_error("incorrect number of array elements");
            }

            for (Expr* element : initializer->elements) {
                analyzeInitializer(element, expectedType->elementType, scope);
            }
            expression->type = expectedType;
        }else {
            if (expression->kind == ExprKind::ArrayInitializer) {
                throw std::runtime_error("unexpected array initializer");
            }

            const Type* actualType = analyzeExpr(expression, scope);
            if (actualType != expectedType) {
                throw std::runtime_error("array element type mismatch");
            }
        }
    }
}