#include "engines/bergamot/model_files.h"

#include <string_view>
#include <system_error>

namespace screenlingo::bergamot {

namespace {

std::string folderName(const LanguagePair& pair) {
    return pair.source + "-" + pair.target;
}

std::optional<std::filesystem::path> fileStartingWith(const std::filesystem::path& folder,
                                                      std::string_view prefix) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
        if (entry.is_regular_file() && entry.path().filename().string().starts_with(prefix)) {
            return entry.path();
        }
    }
    return std::nullopt;
}

std::optional<ModelFiles> readModelFolder(const std::filesystem::path& folder) {
    auto model = fileStartingWith(folder, "model.");
    auto shortlist = fileStartingWith(folder, "lex.");
    auto vocabulary = fileStartingWith(folder, "vocab.");
    if (!model || !shortlist || !vocabulary) {
        return std::nullopt;
    }
    return ModelFiles{.model = std::move(*model),
                      .shortlist = std::move(*shortlist),
                      .vocabulary = std::move(*vocabulary)};
}

}  // namespace

ModelCatalog::ModelCatalog(const std::filesystem::path& translationDirectory) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(translationDirectory, error)) {
        if (!entry.is_directory()) {
            continue;
        }
        if (auto files = readModelFolder(entry.path())) {
            modelsByFolder_.emplace(entry.path().filename().string(), std::move(*files));
        }
    }
}

std::optional<ModelFiles> ModelCatalog::find(const LanguagePair& pair) const {
    const auto found = modelsByFolder_.find(folderName(pair));
    if (found == modelsByFolder_.end()) {
        return std::nullopt;
    }
    return found->second;
}

}  // namespace screenlingo::bergamot
