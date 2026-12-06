#ifndef COMPILER_TYPE_H
#define COMPILER_TYPE_H

namespace compiler {
    enum class TypeKind {
        I64,
        Bool,
        Void,
        Pointer,
        Array
    };

    struct Type {
        TypeKind kind;

        const Type* pointee{};
        const Type* elementType{};
        std::uint64_t elementCount{};

        Type(TypeKind kind, const Type* pointee = nullptr)
            :kind(kind), pointee(pointee)
        {}

        Type(const Type* elementType, std::uint64_t elementCount)
            : kind(TypeKind::Array),
              elementType(elementType),
              elementCount(elementCount)
        {}
    };
}

#endif //COMPILER_TYPE_H