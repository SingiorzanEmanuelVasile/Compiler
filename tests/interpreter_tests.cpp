#include "../src/parsing/ast.h"
#include "../src/parsing/ast_arena.h"
#include "../src/interpreter/interpreter.h"
#include "../src/parsing/lexer.h"
#include "../src/parsing/parser.h"
#include "../src/sema/sema.h"
#include "../src/parsing/source_manager.h"
#include "../src/parsing/token.h"
#include "../src/sema/type_context.h"

#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace compiler;

void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(std::string(message));
    }
}

RuntimeValue runSource(std::string source) {
    SourceManager sourceManager;
    AstArena arena;
    TypeContext typeContext;

    std::uint32_t file = sourceManager.addSource(
        "test",
        std::move(source)
    );

    Lexer lexer(sourceManager, file);
    std::vector<Token> tokens = lexer.lex();

    Parser parser(sourceManager, tokens, arena);
    TranslationUnit unit = parser.parseTranslationUnit();

    Sema sema(sourceManager, typeContext, arena);
    sema.analyze(unit);

    FunctionDecl* mainFunction = nullptr;

    for (Decl* declaration : unit.declarations) {
        auto* function =
            static_cast<FunctionDecl*>(declaration);

        if (sourceManager.getText(function->nameSpan) == "main") {
            mainFunction = function;
            break;
        }
    }

    if (mainFunction == nullptr) {
        throw std::runtime_error("main function not found");
    }

    Interpreter interpreter(unit);

    return interpreter.run(mainFunction);
}

void testArithmetic() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                return 2 + 3 * 4 - 5;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 9, "expected result 9");
}

void testUnaryExpression() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                return -10 + 3;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == -7, "expected result -7");
}

void testBooleanExpression() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> bool {
                return !(2 > 3) && (4 == 4);
            }
        )"
    );

    require(result.isBool(), "expected bool result");
    require(result.asBool(), "expected true");
}

void testVariableAssignment() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                let x: i64 = 10;
                x = x + 5;
                return x;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 15, "expected result 15");
}

void testIfElse() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                let x: i64 = 4;

                if (x > 3) {
                    return 10;
                } else {
                    return 20;
                }
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 10, "expected result 10");
}

void testWhileLoop() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                let x: i64 = 0;

                while (x < 5) {
                    x = x + 1;
                }

                return x;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 5, "expected result 5");
}

void testNestedAssignment() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                let x: i64 = 1;

                {
                    x = 7;
                }

                return x;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 7, "expected result 7");
}

void testShadowing() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                let x: i64 = 10;

                {
                    let x: i64 = 20;
                    x = x + 1;
                }

                return x;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 10, "expected outer x to remain 10");
}

void testFunctionCall() {
    RuntimeValue result = runSource(
        R"(
            fn add(a: i64, b: i64) -> i64 {
                return a + b;
            }

            fn main() -> i64 {
                return add(20, 22);
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 42, "expected result 42");
}

void testForwardFunctionCall() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> i64 {
                return add(30, 12);
            }

            fn add(a: i64, b: i64) -> i64 {
                return a + b;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 42, "expected result 42");
}

void testRecursion() {
    RuntimeValue result = runSource(
        R"(
            fn factorial(n: i64) -> i64 {
                if (n <= 1) {
                    return 1;
                }

                return n * factorial(n - 1);
            }

            fn main() -> i64 {
                return factorial(5);
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 120, "expected factorial(5) == 120");
}

void testVoidFunction() {
    RuntimeValue result = runSource(
        R"(
            fn doNothing() -> void {
                return;
            }

            fn main() -> i64 {
                doNothing();
                return 7;
            }
        )"
    );

    require(result.isI64(), "expected i64 result");
    require(result.asI64() == 7, "expected result 7");
}

void testLogicalAndShortCircuit() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> bool {
                return false && (1 / 0 == 0);
            }
        )"
    );

    require(result.isBool(), "expected bool result");
    require(!result.asBool(), "expected false");
}

void testLogicalOrShortCircuit() {
    RuntimeValue result = runSource(
        R"(
            fn main() -> bool {
                return true || (1 / 0 == 0);
            }
        )"
    );

    require(result.isBool(), "expected bool result");
    require(result.asBool(), "expected true");
}

void testDivisionByZero() {
    bool threw = false;

    try {
        runSource(
            R"(
                fn main() -> i64 {
                    return 10 / 0;
                }
            )"
        );
    }
    catch (const std::runtime_error&) {
        threw = true;
    }

    require(threw, "expected division by zero to throw");
}

void runTest(std::string_view name, void (*test)()) {
    try {
        test();

        std::cout
            << "[PASS] "
            << name
            << '\n';
    }
    catch (const std::exception& exception) {
        std::cerr
            << "[FAIL] "
            << name
            << ": "
            << exception.what()
            << '\n';

        throw;
    }
}

int main() {
    try {
        runTest("arithmetic", testArithmetic);
        runTest("unary expression", testUnaryExpression);
        runTest("boolean expression", testBooleanExpression);
        runTest("variable assignment", testVariableAssignment);
        runTest("if else", testIfElse);
        runTest("while loop", testWhileLoop);
        runTest("nested assignment", testNestedAssignment);
        runTest("shadowing", testShadowing);
        runTest("function call", testFunctionCall);
        runTest("forward function call", testForwardFunctionCall);
        runTest("recursion", testRecursion);
        runTest("void function", testVoidFunction);
        runTest("logical and short circuit", testLogicalAndShortCircuit);
        runTest("logical or short circuit", testLogicalOrShortCircuit);
        runTest("division by zero", testDivisionByZero);

        std::cout << "All interpreter tests passed.\n";
        return 0;
    }
    catch (...) {
        return 1;
    }
}