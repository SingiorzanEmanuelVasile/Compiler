#ifndef COMPILER_TYPE_H
#define COMPILER_TYPE_H

namespace compiler {
    enum class TypeKind {
        I64,
        Bool,
        Void
    };

    struct Type {
        TypeKind kind;

        Type(TypeKind kind)
            :kind(kind)
        {}
    };
}

#endif //COMPILER_TYPE_H