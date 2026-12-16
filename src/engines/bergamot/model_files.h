#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

#include "core/language.h"

namespace screenlingo::bergamot {

struct ModelFiles {
    std::filesystem::path model;
    std::filesystem::path shortlist;
    std::filesystem::path vocabulary;
};

// The translation models installed under one directory, one folder per
// language pair named "<source>-<target>".
class ModelCatalog {
public:
    explicit ModelCatalog(const std::filesystem::path& translationDirectory);

    [[nodiscard]] std::optional<ModelFiles> find(const LanguagePair& pair) const;

private:
    std::map<std::string, ModelFiles> modelsByFolder_;
};

}  // namespace screenlingo::bergamot
