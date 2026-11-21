#ifndef COMPILER_SOURCE_SPAN_H
#define COMPILER_SOURCE_SPAN_H

#include <cstdint>

namespace compiler {

    struct SourceSpan {
        std::uint32_t file{};
        std::uint32_t begin{};
        std::uint32_t end{};
    };

}

#endif //COMPILER_SOURCE_SPAN_H