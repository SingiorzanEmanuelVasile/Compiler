#ifndef COMPILER_TYPE_CONTEXT_H
#define COMPILER_TYPE_CONTEXT_H

#include "type.h"
#include <unordered_map>
#include <cstdint>
#include <cstddef>
#include <functional>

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

        const Type* getPointerType(const Type* pointee) {
            auto iterator = pointerTypes_.find(pointee);

            if (iterator != pointerTypes_.end()) {
                return &iterator->second;
            }
            auto [newIterator, inserted] = pointerTypes_.emplace(pointee, Type{TypeKind::Pointer, pointee});

            return &newIterator->second;
        }

        const Type* getArrayType(const Type* elementType, std::uint64_t elementCount) {
            ArrayTypeKey key{elementType, elementCount};
            auto iterator = arrayTypes_.find(key);

            if (iterator != arrayTypes_.end()) {
                return &iterator->second;
            }

            auto [newIterator, inserted] = arrayTypes_.emplace(key, Type{elementType, elementCount});
            return &newIterator->second;
        }

    private:
        Type i64Type_;
        Type boolType_;
        Type voidType_;

        std::unordered_map<const Type*, Type> pointerTypes_;

        struct ArrayTypeKey {
            const Type* elementType;
            std::uint64_t elementCount;

            bool operator==(const ArrayTypeKey& other) const{
                return elementType == other.elementType && elementCount == other.elementCount;
            }
        };

        struct ArrayTypeKeyHash {
            std::size_t operator()(const ArrayTypeKey& key) const noexcept {
                std::size_t h1 = std::hash<const Type*>{}(key.elementType);
                std::size_t h2 = std::hash<std::uint64_t>{}(key.elementCount);

                return h1 ^ (h2 + 0x9e3779b9u + (h1 << 6) + (h1 >> 2));
            }
        };


        std::unordered_map<ArrayTypeKey, Type, ArrayTypeKeyHash> arrayTypes_;

    };
}

#endif //COMPILER_TYPE_CONTEXT_H