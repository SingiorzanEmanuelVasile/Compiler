
cmake_minimum_required(VERSION 3.20)

project(Compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# ============================================================
# Compiler core
# ============================================================

add_library(compiler_core
        src/parsing/source_manager.cpp
        src/parsing/lexer.cpp
        src/parsing/parser.cpp

        src/sema/sema.cpp

        src/interpreter/interpreter.cpp

        src/ir/ir.cpp
        src/ir/ir_builder.cpp
        src/ir/ir_lowering.cpp

        src/mir/mir_builder.cpp
        src/mir/mir_lowering.cpp

        src/backend/stack_frame.cpp
        src/backend/x86_64_emitter.cpp
        src/ir/ir_printer.cpp
        src/ir/ir_printer.h
        src/ir/cfg.cpp
        src/ir/cfg.h
        src/ir/dominators.cpp
        src/ir/dominators.h
        src/ir/mem2reg.h
        src/ir/mem2reg.cpp
)

target_include_directories(compiler_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/parsing
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sema
        ${CMAKE_CURRENT_SOURCE_DIR}/src/interpreter
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ir
        ${CMAKE_CURRENT_SOURCE_DIR}/src/mir
        ${CMAKE_CURRENT_SOURCE_DIR}/src/backend
)


# ============================================================
# Main compiler executable
# ============================================================

add_executable(Compiler
        src/main.cpp
)

target_link_libraries(Compiler PRIVATE compiler_core)


# ============================================================
# Tests
# ============================================================

enable_testing()


add_executable(lexer_tests
        tests/lexer_tests.cpp
)

target_link_libraries(lexer_tests PRIVATE compiler_core)

add_test(
        NAME lexer_tests
        COMMAND lexer_tests
)


add_executable(ast_arena_tests
        tests/ast_arena_tests.cpp
)

target_link_libraries(ast_arena_tests PRIVATE compiler_core)

add_test(
        NAME ast_arena_tests
        COMMAND ast_arena_tests
)


add_executable(parser_tests
        tests/parser_tests.cpp
)

target_link_libraries(parser_tests PRIVATE compiler_core)

add_test(
        NAME parser_tests
        COMMAND parser_tests
)


add_executable(sema_tests
        tests/sema_tests.cpp
)

target_link_libraries(sema_tests PRIVATE compiler_core)

add_test(
        NAME sema_tests
        COMMAND sema_tests
)


add_executable(interpreter_tests
        tests/interpreter_tests.cpp
)

target_link_libraries(interpreter_tests PRIVATE compiler_core)

add_test(
        NAME interpreter_tests
        COMMAND interpreter_tests
)
