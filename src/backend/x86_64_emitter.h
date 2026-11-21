#ifndef COMPILER_X86_64_EMITTER_H
#define COMPILER_X86_64_EMITTER_H

#include "../mir/mir.h"
#include <ostream>

namespace compiler {
    void emitX86_64(const MachineModule& module, std::ostream& out);
}

#endif //COMPILER_X86_64_EMITTER_H