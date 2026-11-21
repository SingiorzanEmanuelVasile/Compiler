#ifndef COMPILER_TYPE_CONTEXT_H
#define COMPILER_TYPE_CONTEXT_H

#include "type.h"

namespace compiler {
    class TypeContext {
    public:
        TypeContext()
            : i64Type_(TypeKind::I64),
              boolType_(TypeKind::Bool),
              voidType_(TypeKind::Void)
        {}

        const Type* getI64Type() const{
            return &i64Type_;
        }

        const Type* getBoolType() const{
            return &boolType_;
        }

        const Type* getVoidType() const{
            return &voidType_;
        }

    private:
        Type i64Type_;
        Type boolType_;
        Type voidType_;
    };
}

#endif //COMPILER_TYPE_CONTEXT_H