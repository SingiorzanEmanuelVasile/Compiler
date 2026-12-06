#ifndef COMPILER_INTERPRETER_H
#define COMPILER_INTERPRETER_H

#include "../parsing/ast.h"
#include "runtime_evironment.h"
#include "runtime_value.h"
#include <optional>

namespace compiler {

    enum ExecutionKind {
        Normal,
        Return,
        Break,
        Continue
    };

    struct ExecutionResult {
        ExecutionKind kind{};
        RuntimeValue value{};
    };

    class Interpreter {
    public:
        Interpreter(TranslationUnit& unit);

        RuntimeValue evalExpr(Expr* expr, RuntimeEnvironment& environment);
        RuntimeValue run(FunctionDecl* entry);
    private:
        RuntimeValue callFunction(FunctionSymbol* function, const std::vector<RuntimeValue>& arguments);
        RuntimeValue* evalLValue(Expr* expr, RuntimeEnvironment& environment);

        std::unordered_map<FunctionSymbol*, FunctionDecl*> functions_;

        ExecutionResult execStatement(Stmt* statement,RuntimeEnvironment& environment);
        ExecutionResult execBlock(BlockStmt* block,RuntimeEnvironment& environment);
    };

}

#endif //COMPILER_INTERPRETER_H