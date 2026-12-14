#include "source_manager.h"
#include "lexer.h"
#include "parser.h"
#include "ast_arena.h"
#include "sema.h"
#include "type_context.h"
#include "ir_lowering.h"
#include "mir_lowering.h"
#include "x86_64_emitter.h"
#include "mem2reg.h"
#include "ir_printer.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <exception>

int main(int argc, char* argv[]) {
    try {
        if (argc != 2) {
            std::cerr << "Usage: Compiler <source-file>\n";
            return 1;
        }

        std::ifstream input(argv[1], std::ios::binary);

        if (!input) {
            std::cerr << "Cannot open source file\n";
            return 1;
        }

        std::string contents(
            std::istreambuf_iterator<char>{input},
            std::istreambuf_iterator<char>{}
        );

        compiler::SourceManager sourceManager;
        std::uint32_t fileId =
            sourceManager.addSource(argv[1], std::move(contents));

        compiler::Lexer lexer(sourceManager, fileId);
        std::vector<compiler::Token> tokens = lexer.lex();

        compiler::AstArena arena;
        compiler::Parser parser(sourceManager, tokens, arena);
        compiler::TranslationUnit unit = parser.parseTranslationUnit();

        compiler::TypeContext typeContext;
        compiler::Sema sema(sourceManager, typeContext, arena);
        sema.analyze(unit);

        std::cerr << "Sema OK\n";

        compiler::IRLowering irLowering(sourceManager);

        std::cerr << "Starting IR lowering\n";

        compiler::ModuleIR irModule = irLowering.lower(unit);

        std::cerr << "IR lowering OK\n";

        for (compiler::FunctionIR& function : irModule.functions) {
            compiler::mem2reg(function);
        }

        std::cerr << "Mem2Reg OK\n";

        compiler::printIR(irModule, std::cout);

        compiler::MIRLowering mirLowering;
        compiler::MachineModule machineModule = mirLowering.lowerModule(irModule);

        std::ofstream output("test.s");

        if (!output) {
            std::cerr << "Cannot create assembly file\n";
            return 1;
        }

        compiler::emitX86_64(machineModule, output);

        output.close();

        if (!output) {
            std::cerr << "Cannot write assembly file\n";
            return 1;
        }

        std::cerr << "IR lowering OK\n";

        std::cout << "Assembly generated successfully\n";
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}