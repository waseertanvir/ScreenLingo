#pragma once

#include <filesystem>
#include <memory>

#include "core/translator.h"
#include "engines/bergamot/export.h"

namespace screenlingo::bergamot {

// Offers every language pair with a model under <modelDirectory>/translation,
// one folder per pair named like "de-en". Models load on first use.
SCREENLINGO_BERGAMOT_API std::unique_ptr<Translator> makeTranslator(
    const std::filesystem::path& modelDirectory);

}  // namespace screenlingo::bergamot
