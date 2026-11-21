#ifndef COMPILER_RUNTIME_VALUE_H
#define COMPILER_RUNTIME_VALUE_H

#include <cstdint>
#include <variant>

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

        bool isVoid() const {
            return std::holds_alternative<std::monostate>(value_);
        }

        bool isI64() const {
            return std::holds_alternative<std::int64_t>(value_);
        }

        bool isBool() const {
            return std::holds_alternative<bool>(value_);
        }

        std::int64_t asI64() const {
            return std::get<std::int64_t>(value_);
        }

        bool asBool() const {
            return std::get<bool>(value_);
        }

    private:
        std::variant<std::monostate, std::int64_t, bool> value_;
    };
}

#endif //COMPILER_RUNTIME_VALUE_H