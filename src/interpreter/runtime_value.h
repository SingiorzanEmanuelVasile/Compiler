#ifndef COMPILER_RUNTIME_VALUE_H
#define COMPILER_RUNTIME_VALUE_H

#include <cstdint>
#include <variant>
#include <vector>
#include <utility>

namespace compiler {
    class RuntimeValue {
    public:
        RuntimeValue()
            :value_(std::monostate{})
        {}

        RuntimeValue(std::int64_t value)
            :value_(value)
        {}

        RuntimeValue(bool value)
            :value_(value)
        {}

        RuntimeValue(RuntimeValue* value)
            :value_(value)
        {}

        RuntimeValue(std::vector<RuntimeValue> value)
            : value_(std::move(value))
        {}

        bool isVoid() const {
            return std::holds_alternative<std::monostate>(value_);
        }

        bool isI64() const {
            return std::holds_alternative<std::int64_t>(value_);
        }

        bool isBool() const {
            return std::holds_alternative<bool>(value_);
        }

        bool isPointer() const {
            return std::holds_alternative<RuntimeValue*>(value_);
        }

        bool isArray() const {
            return std::holds_alternative<std::vector<RuntimeValue>>(value_);
        }

        std::int64_t asI64() const {
            return std::get<std::int64_t>(value_);
        }

        bool asBool() const {
            return std::get<bool>(value_);
        }

        RuntimeValue* asPointer() const {
            return std::get<RuntimeValue*>(value_);
        }

        std::vector<RuntimeValue>& asArray() {
            return std::get<std::vector<RuntimeValue>>(value_);
        }

        const std::vector<RuntimeValue>& asArray() const {
            return std::get<std::vector<RuntimeValue>>(value_);
        }

    private:
        std::variant<std::monostate, std::int64_t, bool, RuntimeValue*, std::vector<RuntimeValue>> value_;
    };
}

#endif //COMPILER_RUNTIME_VALUE_H