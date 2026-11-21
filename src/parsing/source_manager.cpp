#include "source_manager.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace compiler {

    std::uint32_t SourceManager::addSource(std::string path, std::string contents) {
        if (files_.size() >= std::numeric_limits<std::uint32_t>::max()) {
            throw std::overflow_error("too many source files");
        }

        const auto id = static_cast<std::uint32_t>(files_.size());

        files_.push_back(SourceFile{std::move(path), std::move(contents)});

        return id;
    }

    const SourceManager::SourceFile& SourceManager::getFile(std::uint32_t fileId) const {
        if (fileId >= files_.size()) {
            throw std::runtime_error("invalid source file id");
        }

        return files_[fileId];
    }

    std::string_view SourceManager::getText(SourceSpan span) const {
        const SourceFile& file = getFile(span.file);

        return std::string_view(file.contents).substr(span.begin, span.end - span.begin);
    }

} // namespace compiler