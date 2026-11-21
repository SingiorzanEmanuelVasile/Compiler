#include "ir_lowering.h"

#include "../sema/type.h"
#include "ir_builder.h"

#include <stdexcept>
#include <limits>

namespace compiler {
    TypeIR IRLowering::lowerType(const Type* type) const {
        if (type == nullptr) {
            throw std::logic_error("cannot lower null type");
        }

        switch (type->kind) {
            case TypeKind::I64:
                return TypeIR::I64;

            case TypeKind::Bool:
                return TypeIR::Bool;

            case TypeKind::Void:
                return TypeIR::Void;

            default:
                throw std::logic_error("unsupported type in IR lowering");
        }
    }

    void IRLowering::assignFunctionIds(TranslationUnit& translationUnit) {
        functionIds_.clear();

        for (Decl* declaration : translationUnit.declarations) {
            if (declaration->kind != DeclKind::Function) {
                continue;
            }

            FunctionDecl* functionDecl = static_cast<FunctionDecl*>(declaration);

            FunctionSymbol* functionSymbol = static_cast<FunctionSymbol*>(functionDecl->symbol);

            FunctionId functionId{static_cast<std::uint32_t>(functionIds_.size())};

            auto [value, inserted] = functionIds_.emplace(functionSymbol, functionId);

            if (!inserted) {
                throw std::logic_error("Already inserted value");
            }
        }
    }

    FunctionIR IRLowering::lowerFunction(FunctionDecl* functionDecl) {
        parameterValues_.clear();
        localSlots_.clear();

        FunctionSymbol* symbol = static_cast<FunctionSymbol*>(functionDecl->symbol);

        FunctionIR function{};

        function.functionId = functionIds_.at(symbol);
        function.returnType = lowerType(symbol->returnType);
        function.name = std::string(sourceManager_.getText(functionDecl->nameSpan));

        IRBuilder builder(function);

        for (ParameterSymbol* parameter : symbol->parameters) {
            ValueId value = builder.createParameter(lowerType(parameter->type));

            parameterValues_.emplace(parameter, value);
        }

        function.entryBlockId = builder.createBlock();
        builder.setCurrentBlockId(function.entryBlockId);
        lowerBlock(functionDecl->body, builder);

        if (builder.hasCurrentBlock() && !builder.currentBlockHasExit()) {
            if (function.returnType != TypeIR::Void) {
                throw std::logic_error("missing return");
            }

            builder.emitReturn(std::nullopt);
        }

        return function;
    }

    void IRLowering::lowerBlock(BlockStmt* block, IRBuilder& builder) {
        for (Stmt* statement : block->statements) {
            if (!builder.hasCurrentBlock()) {
                break;
            }

            if (builder.currentBlockHasExit()) {
                break;
            }

            lowerStatement(statement, builder);
        }
    }

   void IRLowering::lowerStatement(Stmt* statement, IRBuilder& builder) {
    switch (statement->kind) {
        case StmtKind::Block: {
            auto* block = static_cast<BlockStmt*>(statement);

            lowerBlock(block, builder);
            return;
        }

        case StmtKind::Declaration: {
            auto* declarationStatement = static_cast<DeclStmt*>(statement);

            auto* variable = static_cast<VarDecl*>(declarationStatement->declaration);

            auto* variableSymbol = static_cast<VariableSymbol*>(variable->symbol);

            std::optional<ValueId> initializer = lowerExpression(variable->initializer, builder);

            if (!initializer.has_value()) {
                throw std::logic_error("variable initializer does not produce a value");
            }

            LocalSlotId slot = builder.createLocalSlot(lowerType(variableSymbol->type));

            localSlots_.emplace(variableSymbol, slot);

            builder.emitStore(slot, *initializer);

            return;
        }

        case StmtKind::Assignment: {
            auto* assignment = static_cast<AssignmentStmt*>(statement);

            auto* target = static_cast<NameExpr*>(assignment->target);

            auto* variable = static_cast<VariableSymbol*>(target->symbol);

            auto iterator = localSlots_.find(variable);

            if (iterator == localSlots_.end()) {
                throw std::logic_error("variable has no IR local slot");
            }

            std::optional<ValueId> value = lowerExpression(assignment->value, builder);

            if (!value.has_value()) {
                throw std::logic_error("assignment value does not produce a value");
            }

            builder.emitStore(iterator->second, *value);

            return;
        }

        case StmtKind::Expression: {
            auto* expressionStatement = static_cast<ExpressionStmt*>(statement);

            lowerExpression(expressionStatement->expression, builder);

            return;
        }

        case StmtKind::Return: {
            auto* returnStatement = static_cast<ReturnStmt*>(statement);

            if (returnStatement->value == nullptr) {
                builder.emitReturn(std::nullopt);
                return;
            }

            std::optional<ValueId> value = lowerExpression(returnStatement->value, builder);

            if (!value.has_value()) {
                throw std::logic_error("return expression does not produce a value");
            }

            builder.emitReturn(*value);
            return;
        }

        case StmtKind::If: {
            lowerIfStatement(static_cast<IfStmt*>(statement), builder);

            return;
        }

        case StmtKind::While: {
            lowerWhileStatement(static_cast<WhileStmt*>(statement), builder);

            return;
        }
    }

    throw std::logic_error("unknown statement kind");
}

    std::optional<ValueId> IRLowering::lowerExpression(Expr* expression, IRBuilder& builder) {
        switch (expression->kind) {
            case ExprKind::IntegerLiteral: {
                auto* integer = static_cast<IntegerLiteralExpr*>(expression);

                return builder.emitConstI64(integer->value);
            }

            case ExprKind::BoolLiteral: {
                auto* boolean = static_cast<BoolLiteralExpr*>(expression);

                return builder.emitConstBool(boolean->value);
            }

            case ExprKind::Name: {
                auto* name = static_cast<NameExpr*>(expression);

                switch (name->symbol->kind) {
                    case SymbolKind::Variable: {
                        auto* variable = static_cast<VariableSymbol*>(name->symbol);

                        auto iterator = localSlots_.find(variable);

                        if (iterator == localSlots_.end()) {
                            throw std::logic_error("variable has no IR local slot");
                        }

                        return builder.emitLoad(iterator->second);
                    }

                    case SymbolKind::Parameter: {
                        auto* parameter = static_cast<ParameterSymbol*>(name->symbol);

                        auto iterator = parameterValues_.find(parameter);

                        if (iterator == parameterValues_.end()) {
                            throw std::logic_error("parameter has no IR value");
                        }

                        return iterator->second;
                    }

                    case SymbolKind::Function: {
                        throw std::logic_error("function cannot be lowered as a value");
                    }

                    default:
                        throw std::logic_error("unknown symbol kind");
                }
            }

            case ExprKind::Unary: {
                auto* unary = static_cast<UnaryExpr*>(expression);

                std::optional<ValueId> operand = lowerExpression(unary->operand, builder);

                if (!operand.has_value()) {
                    throw std::logic_error("unary operand does not produce a value");
                }

                switch (unary->op) {
                    case UnaryOp::Negate:
                        return builder.emitUnary(UnaryOpIR::Negate, *operand);

                    case UnaryOp::LogicalNot:
                        return builder.emitUnary(UnaryOpIR::LogicalNot, *operand);
                }

                throw std::logic_error("unknown unary operator");
            }

            case ExprKind::Binary: {
                auto* binary = static_cast<BinaryExpr*>(expression);

                if (binary->op ==BinaryOp::LogicalAnd) {
                    return lowerLogicalAnd(binary, builder);
                }

                if (binary->op == BinaryOp::LogicalOr) {
                    return lowerLogicalOr(binary, builder);
                }

                std::optional<ValueId> left = lowerExpression(binary->left, builder);

                std::optional<ValueId> right = lowerExpression(binary->right, builder);

                if (!left.has_value() || !right.has_value()) {
                    throw std::logic_error("binary operand does not produce a value");
                }

                switch (binary->op) {
                    case BinaryOp::Add:
                        return builder.emitBinary(BinaryOpIR::Add, *left, *right);

                    case BinaryOp::Substract:
                        return builder.emitBinary(BinaryOpIR::Substract, *left, *right);

                    case BinaryOp::Multiply:
                        return builder.emitBinary(BinaryOpIR::Multiply, *left, *right);

                    case BinaryOp::Divide:
                        return builder.emitBinary(BinaryOpIR::Divide, *left, *right);

                    case BinaryOp::Remainder:
                        return builder.emitBinary(BinaryOpIR::Remainder, *left, *right);

                    case BinaryOp::Equal:
                        return builder.emitBinary(BinaryOpIR::Equal, *left, *right);

                    case BinaryOp::NotEqual:
                        return builder.emitBinary(BinaryOpIR::NotEqual, *left, *right);

                    case BinaryOp::Less:
                        return builder.emitBinary(BinaryOpIR::Less, *left, *right);

                    case BinaryOp::LessEqual:
                        return builder.emitBinary(BinaryOpIR::LessEqual, *left, *right);

                    case BinaryOp::Greater:
                        return builder.emitBinary(BinaryOpIR::Greater, *left, *right);

                    case BinaryOp::GreaterEqual:
                        return builder.emitBinary(BinaryOpIR::GreaterEqual, *left, *right);

                    case BinaryOp::LogicalAnd:
                    case BinaryOp::LogicalOr:
                        break;
                }

                throw std::logic_error("unknown binary operator");
            }

            case ExprKind::Call: {
                auto* call = static_cast<CallExpr*>(expression);

                auto* calleeName = static_cast<NameExpr*>(call->callee);

                auto* function = static_cast<FunctionSymbol*>(calleeName->symbol);

                auto functionIterator = functionIds_.find(function);

                if (functionIterator == functionIds_.end()) {
                    throw std::logic_error(
                        "function has no IR function id"
                    );
                }

                std::vector<ValueId> arguments;
                arguments.reserve(call->arguments.size());

                for (Expr* argument : call->arguments) {
                    std::optional<ValueId> value =
                        lowerExpression(argument, builder);

                    if (!value.has_value()) {
                        throw std::logic_error("function argument does not produce a value");
                    }

                    arguments.push_back(*value);
                }

                return builder.emitCall(functionIterator->second, std::move(arguments), lowerType(function->returnType));
            }

            default:
                throw std::logic_error("unknown expression kind");
        }
    }

    std::optional<ValueId> IRLowering::lowerLogicalAnd(BinaryExpr* expression, IRBuilder& builder) {
        std::optional<ValueId> left = lowerExpression(expression->left, builder);

        if (!left.has_value()) {
            throw std::logic_error("left operand of && does not produce a value");
        }

        LocalSlotId resultSlot = builder.createLocalSlot(TypeIR::Bool);

        BlockId rightBlock = builder.createBlock();
        BlockId falseBlock = builder.createBlock();
        BlockId mergeBlock = builder.createBlock();

        builder.emitBranch(*left, rightBlock, falseBlock);

        builder.setCurrentBlockId(falseBlock);

        ValueId falseValue = builder.emitConstBool(false);

        builder.emitStore(resultSlot, falseValue);

        builder.emitJump(mergeBlock);

        builder.setCurrentBlockId(rightBlock);

        std::optional<ValueId> right = lowerExpression(expression->right, builder);

        if (!right.has_value()) {
            throw std::logic_error("right operand of && does not produce a value");
        }

        builder.emitStore(resultSlot,*right);

        builder.emitJump(mergeBlock);

        builder.setCurrentBlockId(mergeBlock);

        return builder.emitLoad(resultSlot);
    }

    std::optional<ValueId> IRLowering::lowerLogicalOr(BinaryExpr* expression, IRBuilder& builder) {
        std::optional<ValueId> left = lowerExpression(expression->left, builder);

        if (!left.has_value()) {
            throw std::logic_error("left operand of || does not produce a value");
        }

        LocalSlotId resultSlot = builder.createLocalSlot(TypeIR::Bool);

        BlockId trueBlock = builder.createBlock();
        BlockId rightBlock = builder.createBlock();
        BlockId mergeBlock = builder.createBlock();

        builder.emitBranch(*left, trueBlock, rightBlock);

        builder.setCurrentBlockId(trueBlock);

        ValueId trueValue = builder.emitConstBool(true);

        builder.emitStore(resultSlot, trueValue);

        builder.emitJump(mergeBlock);

        builder.setCurrentBlockId(rightBlock);

        std::optional<ValueId> right = lowerExpression(expression->right, builder);

        if (!right.has_value()) {
            throw std::logic_error("right operand of || does not produce a value");
        }

        builder.emitStore(resultSlot, *right);

        builder.emitJump(mergeBlock);

        builder.setCurrentBlockId(mergeBlock);

        return builder.emitLoad(resultSlot);
    }

    void IRLowering::lowerIfStatement(IfStmt* statement, IRBuilder& builder) {
        std::optional<ValueId> condition = lowerExpression(statement->condition, builder);

        if (!condition.has_value()) {
            throw std::logic_error("if condition does not produce a value");
        }

        BlockId thenBlock = builder.createBlock();

        if (statement->elseBranch == nullptr) {
            BlockId afterBlock = builder.createBlock();

            builder.emitBranch(*condition, thenBlock, afterBlock);

            builder.setCurrentBlockId(thenBlock);

            lowerStatement(statement->thenBranch, builder);

            if (builder.hasCurrentBlock() && !builder.currentBlockHasExit()) {
                builder.emitJump(afterBlock);
            }

            builder.setCurrentBlockId(afterBlock);

            return;
        }

        BlockId elseBlock = builder.createBlock();

        builder.emitBranch(*condition, thenBlock, elseBlock);

        builder.setCurrentBlockId(thenBlock);

        lowerStatement(statement->thenBranch, builder);

        std::optional<BlockId> thenEnd;

        if (builder.hasCurrentBlock() && !builder.currentBlockHasExit()) {
            thenEnd = builder.getCurrentBlock();
        }

        builder.setCurrentBlockId(elseBlock);

        lowerStatement(statement->elseBranch, builder);

        std::optional<BlockId> elseEnd;

        if (builder.hasCurrentBlock() && !builder.currentBlockHasExit()) {
            elseEnd = builder.getCurrentBlock();
        }

        if (!thenEnd.has_value() && !elseEnd.has_value()) {
            builder.clearCurrentBlock();
            return;
        }

        BlockId mergeBlock = builder.createBlock();

        if (thenEnd.has_value()) {
            builder.setCurrentBlockId(*thenEnd);
            builder.emitJump(mergeBlock);
        }

        if (elseEnd.has_value()) {
            builder.setCurrentBlockId(*elseEnd);
            builder.emitJump(mergeBlock);
        }

        builder.setCurrentBlockId(mergeBlock);
    }

    void IRLowering::lowerWhileStatement(WhileStmt* statement, IRBuilder& builder) {
        BlockId conditionBlock = builder.createBlock();

        BlockId bodyBlock = builder.createBlock();

        BlockId afterBlock = builder.createBlock();

        builder.emitJump(conditionBlock);

        builder.setCurrentBlockId(conditionBlock);

        std::optional<ValueId> condition =lowerExpression(statement->condition, builder);

        if (!condition.has_value()) {
            throw std::logic_error("while condition does not produce a value");
        }

        builder.emitBranch(*condition, bodyBlock, afterBlock);

        builder.setCurrentBlockId(bodyBlock);

        lowerStatement(statement->body, builder);

        if (builder.hasCurrentBlock() &&! builder.currentBlockHasExit()) {
            builder.emitJump(conditionBlock);
        }

        builder.setCurrentBlockId(afterBlock);
    }

    ModuleIR IRLowering::lower(TranslationUnit& translationUnit) {
        assignFunctionIds(translationUnit);

        ModuleIR module;

        module.functions.reserve(functionIds_.size());

        for (Decl* declaration : translationUnit.declarations) {
            if (declaration->kind != DeclKind::Function) {
                continue;
            }

            auto* functionDecl =
                static_cast<FunctionDecl*>(declaration);

            module.functions.push_back(
                lowerFunction(functionDecl)
            );
        }

        return module;
    }
}