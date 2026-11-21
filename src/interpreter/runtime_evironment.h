#ifndef COMPILER_RUNTIME_EVIRONMENT_H
#define COMPILER_RUNTIME_EVIRONMENT_H

#include "runtime_value.h"
#include "../sema/symbol.h"

#include <stdexcept>
#include <unordered_map>

namespace compiler {
    class RuntimeEnvironment {
    public:
        RuntimeEnvironment(RuntimeEnvironment* parent = nullptr)
            : parent_(parent)
        {}

        void define(const Symbol* symbol, RuntimeValue value) {
            values_.emplace(symbol, std::move(value));
        }

        RuntimeValue get(const Symbol* symbol) {
            auto iterator = values_.find(symbol);

            if (iterator != values_.end()) {
                return iterator->second;
            }

            if (parent_ != nullptr) {
                return parent_->get(symbol);
            }

            throw std::runtime_error("runtime value not found");
        }

        void assign(const Symbol* symbol, RuntimeValue value) {
            auto iterator = values_.find(symbol);

            if (iterator != values_.end()) {
                iterator->second = std::move(value);
                return;
            }

            if (parent_ != nullptr) {
                parent_->assign(symbol, std::move(value));
                return;
            }

            throw std::runtime_error("runtime value not found");
        }
    private:
        RuntimeEnvironment* parent_{};
        std::unordered_map<const Symbol*, RuntimeValue> values_;
    };
}

#endif //COMPILER_RUNTIME_EVIRONMENT_H