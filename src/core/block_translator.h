#pragma once

#include <cstdint>
#include <span>
#include <stop_token>
#include <string>
#include <vector>

#include "core/language_detector.h"
#include "core/text_block.h"
#include "core/translator.h"

namespace screenlingo {

struct TranslationSettings {
    std::string targetLanguage = "en";
    std::vector<std::string> neverTranslate{};
    // Short screen labels give weak signals; below this the block is left alone.
    float minimumProbability = 0.7F;
};

enum class Outcome : std::uint8_t {
    Translated,
    AlreadyInTarget,
    NeverTranslate,
    UnknownLanguage,
    NoModel,
};

struct TranslatedBlock {
    TextBlock block{};
    std::string sourceLanguage{};  // empty when unknown
    Outcome outcome = Outcome::UnknownLanguage;
    std::string translation{};  // set only when translated
};

// Decides which recognized blocks need translating and translates them, one
// batch per source language.
class BlockTranslator {
public:
    BlockTranslator(LanguageDetector& detector, Translator& translator,
                    TranslationSettings settings);

    // Returns no blocks when stop is requested before the work finishes.
    std::vector<TranslatedBlock> translate(std::span<const TextBlock> blocks,
                                           const std::stop_token& stop);

private:
    TranslatedBlock classify(const TextBlock& block);
    [[nodiscard]] Outcome outcomeFor(const Detection& detection) const;
    bool translateLanguage(std::vector<TranslatedBlock>& blocks, const std::string& language,
                           const std::stop_token& stop);

    LanguageDetector& detector_;
    Translator& translator_;
    TranslationSettings settings_;
};

}  // namespace screenlingo
