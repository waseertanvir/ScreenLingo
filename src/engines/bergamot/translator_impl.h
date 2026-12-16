#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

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
    // Each loaded model costs tens of megabytes, so only the most recently
    // used ones stay in memory.
    static constexpr std::size_t MAX_LOADED_MODELS = 2;

    struct LoadedModel {
        std::string key;
        std::shared_ptr<marian::bergamot::TranslationModel> model;
    };

    std::shared_ptr<marian::bergamot::TranslationModel> modelFor(const LanguagePair& pair);
    [[nodiscard]] std::shared_ptr<marian::bergamot::TranslationModel> loadModel(
        const LanguagePair& pair) const;

    ModelCatalog catalog_;
    std::unique_ptr<marian::bergamot::BlockingService> service_;
    std::vector<LoadedModel> loadedModels_;  // least recently used first
};

}  // namespace screenlingo::bergamot
