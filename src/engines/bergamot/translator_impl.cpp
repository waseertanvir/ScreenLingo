#include "engines/bergamot/translator_impl.h"

#include <translator/parser.h>
#include <translator/response.h>
#include <translator/response_options.h>
#include <translator/service.h>
#include <translator/translation_model.h>

#include <algorithm>
#include <format>
#include <iterator>
#include <stdexcept>

namespace screenlingo::bergamot {

namespace {

// Values follow Firefox's configuration for these models, except the
// workspace: Marian preallocates it, and the default is far more than single
// screen texts need.
constexpr std::string_view MODEL_SETTINGS = R"(
beam-size: 1
normalize: 1.0
word-penalty: 0
max-length-break: 128
mini-batch-words: 1024
workspace: 64
max-length-factor: 2.0
skip-cost: true
cpu-threads: 0
quiet: true
quiet-translation: true
gemm-precision: int8shiftAlphaAll
alignment: soft
)";

std::string quoted(const std::filesystem::path& path) {
    std::string escaped;
    for (const char character : path.string()) {
        if (character == '"' || character == '\\') {
            escaped += '\\';
        }
        escaped += character;
    }
    return '"' + escaped + '"';
}

std::string modelConfig(const ModelFiles& files) {
    return std::format("models: [{}]\nvocabs: [{}, {}]\nshortlist: [{}, false]\n{}",
                       quoted(files.model), quoted(files.vocabulary), quoted(files.vocabulary),
                       quoted(files.shortlist), MODEL_SETTINGS);
}

std::string pairKey(const LanguagePair& pair) {
    return pair.source + "-" + pair.target;
}

std::vector<std::string> targetTexts(std::vector<marian::bergamot::Response>& responses) {
    std::vector<std::string> texts;
    texts.reserve(responses.size());
    for (auto& response : responses) {
        texts.push_back(std::move(response.target.text));
    }
    return texts;
}

}  // namespace

TranslatorImpl::TranslatorImpl(const std::filesystem::path& modelDirectory)
    : catalog_(modelDirectory / "translation"),
      service_(std::make_unique<marian::bergamot::BlockingService>(
          marian::bergamot::BlockingService::Config{})) {}

TranslatorImpl::~TranslatorImpl() = default;

bool TranslatorImpl::supports(const LanguagePair& pair) const {
    return catalog_.find(pair).has_value();
}

std::vector<std::string> TranslatorImpl::translate(std::span<const std::string> texts,
                                                   const LanguagePair& pair, std::stop_token stop) {
    if (stop.stop_requested()) {
        return {};
    }
    auto model = modelFor(pair);
    std::vector<std::string> sources{texts.begin(), texts.end()};
    const std::vector<marian::bergamot::ResponseOptions> options(sources.size());
    // Marian cannot be interrupted mid-batch, so stop is honored around it.
    auto responses = service_->translateMultiple(model, std::move(sources), options);
    if (stop.stop_requested()) {
        return {};
    }
    return targetTexts(responses);
}

std::shared_ptr<marian::bergamot::TranslationModel> TranslatorImpl::modelFor(
    const LanguagePair& pair) {
    const auto key = pairKey(pair);
    const auto loaded = std::ranges::find(loadedModels_, key, &LoadedModel::key);
    if (loaded != loadedModels_.end()) {
        std::rotate(loaded, std::next(loaded), loadedModels_.end());
        return loadedModels_.back().model;
    }
    if (loadedModels_.size() == MAX_LOADED_MODELS) {
        loadedModels_.erase(loadedModels_.begin());
    }
    loadedModels_.push_back({.key = key, .model = loadModel(pair)});
    return loadedModels_.back().model;
}

std::shared_ptr<marian::bergamot::TranslationModel> TranslatorImpl::loadModel(
    const LanguagePair& pair) const {
    const auto files = catalog_.find(pair);
    if (!files) {
        throw std::invalid_argument("no translation model installed for " + pairKey(pair));
    }
    return std::make_shared<marian::bergamot::TranslationModel>(
        marian::bergamot::parseOptionsFromString(modelConfig(*files), /*validate=*/false));
}

}  // namespace screenlingo::bergamot
