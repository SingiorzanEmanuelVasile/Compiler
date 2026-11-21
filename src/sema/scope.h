#ifndef COMPILER_SCOPE_H
#define COMPILER_SCOPE_H

#include "symbol.h"

#include <string>
#include <unordered_map>
#include <utility>

namespace compiler {
    class Scope {
    public:
        Scope(Scope* parent = nullptr)
            : parent_(parent)
        {}

        bool declare(std::string name, Symbol* symbol) {
            if (symbols_.contains(name)) {
                return false;
            }

            symbols_.emplace(std::move(name), symbol);
            return true;
        }

        Symbol* lookup(const std::string& name) const {
            auto iterator = symbols_.find(name);

            if (iterator != symbols_.end()) {
                return (*iterator).second;
            }

            if (parent_ != nullptr) {
                return (*parent_).lookup(name);
            }

            return nullptr;
        }

    private:
        Scope* parent_{};
        std::unordered_map<std::string, Symbol*> symbols_;
    };
}

#endif //COMPILER_SCOPE_H