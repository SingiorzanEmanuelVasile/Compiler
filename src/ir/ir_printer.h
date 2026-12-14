#ifndef COMPILER_IR_PRINTER_H
#define COMPILER_IR_PRINTER_H

#include "ir.h"
#include <ostream>

namespace compiler {
    void printIR(const ModuleIR& module, std::ostream& out);
}

#endif //COMPILER_IR_PRINTER_H