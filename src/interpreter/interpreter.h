#ifndef COMPILER_INTERPRETER_H
#define COMPILER_INTERPRETER_H

#include "../parsing/ast.h"
#include "runtime_evironment.h"
#include "runtime_value.h"
#include <optional>

namespace compiler {

    class Interpreter {
    public:
        Interpreter(TranslationUnit& unit);

        RuntimeValue evalExpr(Expr* expr, RuntimeEnvironment& environment);

        RuntimeValue run(FunctionDecl* entry);
    private:
        RuntimeValue callFunction(FunctionSymbol* function, const std::vector<RuntimeValue>& arguments);

        std::unordered_map<FunctionSymbol*, FunctionDecl*> functions_;

        std::optional<RuntimeValue> execStatement(Stmt* statement,RuntimeEnvironment& environment);

        std::optional<RuntimeValue> execBlock(BlockStmt* block,RuntimeEnvironment& environment);
    };

}

#endif //COMPILER_INTERPRETER_H