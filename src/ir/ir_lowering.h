#ifndef COMPILER_IR_LOWERING_H
#define COMPILER_IR_LOWERING_H

#include "../parsing/ast.h"
#include "ir.h"
#include "../sema/symbol.h"
#include "../parsing/source_manager.h"
#include "ir_builder.h"

#include <unordered_map>

namespace compiler {
    class IRLowering {
    public:
        IRLowering(const SourceManager& sourceManager)
            :sourceManager_(sourceManager)
        {}

        ModuleIR lower(TranslationUnit& translationUnit);

    private:
        TypeIR lowerType(const Type* type) const;

        void assignFunctionIds(TranslationUnit& translationUnit);

        FunctionIR lowerFunction(FunctionDecl* functionDecl);
        void lowerBlock(BlockStmt* block, IRBuilder& builder);
        void lowerStatement(Stmt* statement, IRBuilder& builder);

        std::optional<ValueId> lowerExpression(Expr* expression, IRBuilder& builder);
        std::optional<ValueId> lowerLogicalAnd(BinaryExpr* expression, IRBuilder& builder);
        std::optional<ValueId> lowerLogicalOr(BinaryExpr* expression,IRBuilder& builder);

        void lowerIfStatement(IfStmt* statement, IRBuilder& builder);
        void lowerWhileStatement(WhileStmt* statement, IRBuilder& builder);
        void lowerForStatement(ForStmt* statement, IRBuilder& builder);

        ValueId lowerLValue(Expr* expr, IRBuilder& builder);

        const SourceManager& sourceManager_;

        std::unordered_map<const FunctionSymbol*, FunctionId> functionIds_;
        std::unordered_map<const ParameterSymbol*, ValueId> parameterValues_;
        std::unordered_map<const VariableSymbol*, LocalSlotId> localSlots_;

        struct LoopContext {
            BlockId breakTarget;
            BlockId continueTarget;
        };

        std::optional<LoopContext> loopContext_;

        std::uint32_t sizeOf(const Type* type) const;

        void lowerArrayInitializer(Expr* expression, const Type* type, ValueId baseAddressId, IRBuilder& builder);
    };
}

#endif //COMPILER_IR_LOWERING_H