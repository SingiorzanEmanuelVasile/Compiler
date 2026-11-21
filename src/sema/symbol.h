#ifndef COMPILER_SYMBOL_H
#define COMPILER_SYMBOL_H

#include "../parsing/source_span.h"
#include "type.h"

#include <vector>
#include <utility>

namespace compiler {
    enum class SymbolKind {
        Variable,
        Parameter,
        Function
    };

    struct Symbol {
        SymbolKind kind;
        SourceSpan nameSpan;

        Symbol(SymbolKind kind, SourceSpan nameSpan)
            : kind(kind),
              nameSpan(nameSpan)
        {}
    };

    struct VariableSymbol : Symbol {
        const Type* type{};
        bool isMutable{};

        VariableSymbol(SourceSpan nameSpan,const Type* type, bool isMutable)
            : Symbol(SymbolKind::Variable, nameSpan),
              type(type),
              isMutable(isMutable)
        {}
    };

    struct ParameterSymbol : Symbol {
        const Type* type{};

        ParameterSymbol(SourceSpan nameSpan,const Type* type)
            : Symbol(SymbolKind::Parameter, nameSpan),
              type(type)
        {}
    };

    struct FunctionSymbol : Symbol {
        std::vector<ParameterSymbol*> parameters;
        const Type* returnType{};

        FunctionSymbol(SourceSpan nameSpan, std::vector<ParameterSymbol*> parameters, const Type* returnType)
            : Symbol(SymbolKind::Function, nameSpan),
              parameters(std::move(parameters)),
              returnType(returnType)
        {}
    };
}


#endif //COMPILER_SYMBOL_H