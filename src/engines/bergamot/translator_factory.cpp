#include "engines/bergamot/translator_factory.h"

#include "engines/bergamot/translator_impl.h"

namespace screenlingo::bergamot {

std::unique_ptr<Translator> makeTranslator(const std::filesystem::path& modelDirectory) {
    return std::make_unique<TranslatorImpl>(modelDirectory);
}

}  // namespace screenlingo::bergamot
