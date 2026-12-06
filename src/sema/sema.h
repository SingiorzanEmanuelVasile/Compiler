#ifndef COMPILER_SEMA_H
#define COMPILER_SEMA_H

#include "../parsing/ast.h"
#include "../parsing/source_manager.h"
#include "type.h"
#include "type_context.h"
#include "scope.h"
#include "../parsing/ast_arena.h"

namespace compiler {
    class Sema {
    public:
        Sema(const SourceManager& sourceManager, TypeContext& typeContext, AstArena& arena)
            : sourceManager_(sourceManager),
              typeContext_(typeContext),
              arena_(arena)
        {}

        void analyze(TranslationUnit& unit);
        void analyzeInitializer(Expr* expression, const Type* expectedType, Scope& scope);

    private:
        const Type* resolveType(const TypeSyntax* typeSyntax) const;
        void declareFunction(FunctionDecl* functionDecl);
        const Type* analyzeExpr(Expr* expr, const Scope& scope);

        void analyzeStatement(Stmt* statement, Scope& scope, const Type* returnType, bool inLoop = false);
        void analyzeBlock(BlockStmt* blockStmt, Scope& scope, const Type* returnType, bool inLoop = false);
        void analyzeFunction(FunctionDecl* functionDecl);

        bool isModifiableLValue(const Expr* expr) const;

        Scope globalScope_;

        const SourceManager& sourceManager_;
        TypeContext& typeContext_;
        AstArena& arena_;
    };
}

#endif //COMPILER_SEMA_H