#include "../src/parsing/ast_arena.h"
#include "../src/parsing/lexer.h"
#include "../src/parsing/parser.h"
#include "../src/sema/sema.h"
#include "../src/parsing/source_manager.h"
#include "../src/sema/type_context.h"

#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace compiler;


struct TestProgram {
    SourceManager sourceManager;
    AstArena arena;
    TypeContext typeContext;
    TranslationUnit unit;

    explicit TestProgram(std::string source)
        : unit(parse(sourceManager, arena, std::move(source))) {
        Sema sema(sourceManager, typeContext, arena);
        sema.analyze(unit);
    }

private:
    static TranslationUnit parse(
        SourceManager& sourceManager,
        AstArena& arena,
        std::string source
    ) {
        std::uint32_t file =
            sourceManager.addSource("test", std::move(source));

        Lexer lexer(sourceManager, file);
        std::vector<Token> tokens = lexer.lex();

        Parser parser(sourceManager, tokens, arena);
        return parser.parseTranslationUnit();
    }
};


bool semaRejects(std::string source) {
    try {
        TestProgram program(std::move(source));
    }
    catch (const std::runtime_error&) {
        return true;
    }

    return false;
}


bool testNameResolution() {
    TestProgram program(R"(
        fn identity(x: i64) -> i64 {
            let y: i64 = x;
            return y;
        }
    )");

    auto* function =
        static_cast<FunctionDecl*>(program.unit.declarations[0]);

    auto* parameter =
        function->parameters[0];

    auto* declarationStatement =
        static_cast<DeclStmt*>(function->body->statements[0]);

    auto* variable =
        static_cast<VarDecl*>(declarationStatement->declaration);

    auto* initializer =
        static_cast<NameExpr*>(variable->initializer);

    auto* returnStatement =
        static_cast<ReturnStmt*>(function->body->statements[1]);

    auto* returnedName =
        static_cast<NameExpr*>(returnStatement->value);

    if (function->symbol == nullptr) {
        return false;
    }

    if (parameter->symbol == nullptr) {
        return false;
    }

    if (variable->symbol == nullptr) {
        return false;
    }

    if (initializer->symbol != parameter->symbol) {
        return false;
    }

    if (returnedName->symbol != variable->symbol) {
        return false;
    }

    if (initializer->type != program.typeContext.getI64Type()) {
        return false;
    }

    if (returnedName->type != program.typeContext.getI64Type()) {
        return false;
    }

    return true;
}


bool testFunctionCall() {
    TestProgram program(R"(
        fn foo(x: i64) -> i64 {
            return x;
        }

        fn main() -> i64 {
            return foo(10);
        }
    )");

    auto* foo =
        static_cast<FunctionDecl*>(program.unit.declarations[0]);

    auto* mainFunction =
        static_cast<FunctionDecl*>(program.unit.declarations[1]);

    auto* returnStatement =
        static_cast<ReturnStmt*>(mainFunction->body->statements[0]);

    auto* call =
        static_cast<CallExpr*>(returnStatement->value);

    auto* callee =
        static_cast<NameExpr*>(call->callee);

    if (callee->symbol != foo->symbol) {
        return false;
    }

    if (call->type != program.typeContext.getI64Type()) {
        return false;
    }

    return true;
}


bool testWrongReturnType() {
    return semaRejects(R"(
        fn foo() -> i64 {
            return true;
        }
    )");
}


bool testImmutableAssignment() {
    return semaRejects(R"(
        fn foo() -> i64 {
            const x: i64 = 10;
            x = 20;
            return x;
        }
    )");
}


bool testDuplicateParameters() {
    return semaRejects(R"(
        fn foo(x: i64, x: bool) -> i64 {
            return 0;
        }
    )");
}


bool testMutableAssignment() {
    TestProgram program(R"(
        fn main() -> i64 {
            let x: i64 = 10;
            x = 20;
            return x;
        }
    )");

    auto* function =
        static_cast<FunctionDecl*>(program.unit.declarations[0]);

    auto* declarationStatement =
        static_cast<DeclStmt*>(function->body->statements[0]);

    auto* variable =
        static_cast<VarDecl*>(declarationStatement->declaration);

    auto* assignment =
        static_cast<AssignmentStmt*>(function->body->statements[1]);

    auto* target =
        static_cast<NameExpr*>(assignment->target);

    return target->symbol == variable->symbol &&
           target->type == program.typeContext.getI64Type();
}


bool testDuplicateLocalVariable() {
    return semaRejects(R"(
        fn main() -> i64 {
            let x: i64 = 10;
            let x: i64 = 20;
            return x;
        }
    )");
}


bool testNestedShadowing() {
    TestProgram program(R"(
        fn main() -> i64 {
            let x: i64 = 10;

            {
                let x: bool = true;
            }

            return x;
        }
    )");

    return true;
}


bool testUnknownName() {
    return semaRejects(R"(
        fn main() -> i64 {
            return x;
        }
    )");
}


bool testInvalidIfCondition() {
    return semaRejects(R"(
        fn main() -> i64 {
            if (10) {
                return 1;
            }

            return 0;
        }
    )");
}


bool testInvalidWhileCondition() {
    return semaRejects(R"(
        fn main() -> i64 {
            while (10) {
                return 1;
            }

            return 0;
        }
    )");
}


bool testWrongArgumentCount() {
    return semaRejects(R"(
        fn add(x: i64, y: i64) -> i64 {
            return x + y;
        }

        fn main() -> i64 {
            return add(10);
        }
    )");
}


bool testWrongArgumentType() {
    return semaRejects(R"(
        fn identity(x: i64) -> i64 {
            return x;
        }

        fn main() -> i64 {
            return identity(true);
        }
    )");
}


bool testForwardFunctionCall() {
    TestProgram program(R"(
        fn main() -> i64 {
            return foo();
        }

        fn foo() -> i64 {
            return 42;
        }
    )");

    auto* mainFunction =
        static_cast<FunctionDecl*>(program.unit.declarations[0]);

    auto* fooFunction =
        static_cast<FunctionDecl*>(program.unit.declarations[1]);

    auto* returnStatement =
        static_cast<ReturnStmt*>(mainFunction->body->statements[0]);

    auto* call =
        static_cast<CallExpr*>(returnStatement->value);

    auto* callee =
        static_cast<NameExpr*>(call->callee);

    return callee->symbol == fooFunction->symbol;
}


bool testCallingVariable() {
    return semaRejects(R"(
        fn main() -> i64 {
            let x: i64 = 10;
            x();
            return 0;
        }
    )");
}


bool testVoidReturn() {
    TestProgram program(R"(
        fn foo() -> void {
            return;
        }
    )");

    return true;
}


bool testValueReturnedFromVoid() {
    return semaRejects(R"(
        fn foo() -> void {
            return 10;
        }
    )");
}


bool testMissingReturnValue() {
    return semaRejects(R"(
        fn foo() -> i64 {
            return;
        }
    )");
}


bool testDuplicateFunction() {
    return semaRejects(R"(
        fn foo() -> i64 {
            return 1;
        }

        fn foo() -> i64 {
            return 2;
        }
    )");
}


bool testInitializerTypeMismatch() {
    return semaRejects(R"(
        fn main() -> i64 {
            let x: i64 = true;
            return 0;
        }
    )");
}


bool testArithmeticTypeMismatch() {
    return semaRejects(R"(
        fn main() -> i64 {
            let x: i64 = 10 + true;
            return x;
        }
    )");
}


void runTest(
    const char* name,
    bool (*test)(),
    int& failures
) {
    try {
        if (test()) {
            std::cout << "[PASS] " << name << '\n';
        }
        else {
            std::cout << "[FAIL] " << name << '\n';
            ++failures;
        }
    }
    catch (const std::exception& exception) {
        std::cout
            << "[FAIL] "
            << name
            << ": "
            << exception.what()
            << '\n';

        ++failures;
    }
}


int main() {
    int failures = 0;

    runTest(
        "name resolution",
        testNameResolution,
        failures
    );

    runTest(
        "function call",
        testFunctionCall,
        failures
    );

    runTest(
        "wrong return type",
        testWrongReturnType,
        failures
    );

    runTest(
        "immutable assignment",
        testImmutableAssignment,
        failures
    );

    runTest(
        "duplicate parameters",
        testDuplicateParameters,
        failures
    );

    runTest(
        "mutable assignment",
        testMutableAssignment,
        failures
    );

    runTest(
        "duplicate local variable",
        testDuplicateLocalVariable,
        failures
    );

    runTest(
        "nested shadowing",
        testNestedShadowing,
        failures
    );

    runTest(
        "unknown name",
        testUnknownName,
        failures
    );

    runTest(
        "invalid if condition",
        testInvalidIfCondition,
        failures
    );

    runTest(
        "invalid while condition",
        testInvalidWhileCondition,
        failures
    );

    runTest(
        "wrong argument count",
        testWrongArgumentCount,
        failures
    );

    runTest(
        "wrong argument type",
        testWrongArgumentType,
        failures
    );

    runTest(
        "forward function call",
        testForwardFunctionCall,
        failures
    );

    runTest(
        "calling variable",
        testCallingVariable,
        failures
    );

    runTest(
        "void return",
        testVoidReturn,
        failures
    );

    runTest(
        "value returned from void",
        testValueReturnedFromVoid,
        failures
    );

    runTest(
        "missing return value",
        testMissingReturnValue,
        failures
    );

    runTest(
        "duplicate function",
        testDuplicateFunction,
        failures
    );

    runTest(
        "initializer type mismatch",
        testInitializerTypeMismatch,
        failures
    );

    runTest(
        "arithmetic type mismatch",
        testArithmeticTypeMismatch,
        failures
    );

    if (failures != 0) {
        std::cout
            << failures
            << " sema test(s) failed.\n";

        return 1;
    }

    std::cout << "All sema tests passed.\n";
    return 0;
}