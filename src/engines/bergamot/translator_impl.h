#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "core/translator.h"
#include "engines/bergamot/model_files.h"

namespace marian::bergamot {
class BlockingService;
class TranslationModel;
}  // namespace marian::bergamot

namespace screenlingo::bergamot {

class TranslatorImpl final : public Translator {
public:
    explicit TranslatorImpl(const std::filesystem::path& modelDirectory);
    ~TranslatorImpl() override;

    TranslatorImpl(const TranslatorImpl&) = delete;
    TranslatorImpl& operator=(const TranslatorImpl&) = delete;
    TranslatorImpl(TranslatorImpl&&) = delete;
    TranslatorImpl& operator=(TranslatorImpl&&) = delete;

    [[nodiscard]] bool supports(const LanguagePair& pair) const override;
    std::vector<std::string> translate(std::span<const std::string> texts, const LanguagePair& pair,
                                       std::stop_token stop) override;

private:
    std::shared_ptr<marian::bergamot::TranslationModel> modelFor(const LanguagePair& pair);

    ModelCatalog catalog_;
    std::unique_ptr<marian::bergamot::BlockingService> service_;
    std::map<std::string, std::shared_ptr<marian::bergamot::TranslationModel>> loadedModels_;
};

}  // namespace screenlingo::bergamot
