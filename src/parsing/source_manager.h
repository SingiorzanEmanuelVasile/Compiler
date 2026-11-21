#ifndef COMPILER_SOURCE_MANAGER_H
#define COMPILER_SOURCE_MANAGER_H

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "source_span.h"

namespace compiler {

    class SourceManager {
    public:
        struct SourceFile {
            std::string path;
            std::string contents;
        };

        const SourceFile& getFile(std::uint32_t fileId) const;

        std::uint32_t addSource(std::string path, std::string contents);
        std::string_view getText(SourceSpan span) const;
    private:

        std::vector<SourceFile> files_;
    };

} // namespace compiler

#endif //COMPILER_SOURCE_MANAGER_H