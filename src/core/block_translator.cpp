#include "core/block_translator.h"

#include <algorithm>
#include <set>
#include <utility>

#include "core/text.h"

namespace screenlingo {

namespace {

// Screen text wraps where the layout ends, not where sentences end, so line
// breaks inside a block are only spacing.
std::string asOneParagraph(std::string text) {
    std::ranges::replace(text, '\n', ' ');
    return text;
}

std::set<std::string> languagesAwaitingTranslation(const std::vector<TranslatedBlock>& blocks) {
    std::set<std::string> languages;
    for (const auto& block : blocks) {
        if (block.outcome == Outcome::Translated) {
            languages.insert(block.sourceLanguage);
        }
    }
    return languages;
}

// Short labels are often misdetected ("Comments" as French). If translating
// changed nothing, the text was already in the target language.
void recordTranslation(TranslatedBlock& block, std::string translation) {
    if (sameWording(block.block.text, translation)) {
        block.outcome = Outcome::AlreadyInTarget;
        return;
    }
    block.translation = std::move(translation);
}

std::vector<TranslatedBlock*> blocksIn(std::vector<TranslatedBlock>& blocks,
                                       const std::string& language) {
    std::vector<TranslatedBlock*> matching;
    for (auto& block : blocks) {
        if (block.outcome == Outcome::Translated && block.sourceLanguage == language) {
            matching.push_back(&block);
        }
    }
    return matching;
}

}  // namespace

BlockTranslator::BlockTranslator(LanguageDetector& detector, Translator& translator,
                                 TranslationSettings settings)
    : detector_(detector), translator_(translator), settings_(std::move(settings)) {}

std::vector<TranslatedBlock> BlockTranslator::translate(std::span<const TextBlock> blocks,
                                                        const std::stop_token& stop) {
    std::vector<TranslatedBlock> results;
    results.reserve(blocks.size());
    for (const auto& block : blocks) {
        results.push_back(classify(block));
    }
    for (const auto& language : languagesAwaitingTranslation(results)) {
        if (!translateLanguage(results, language, stop)) {
            return {};
        }
    }
    return results;
}

TranslatedBlock BlockTranslator::classify(const TextBlock& block) {
    TranslatedBlock result{.block = block};
    const auto detection = detector_.detect(asOneParagraph(block.text));
    if (!detection || detection->probability < settings_.minimumProbability) {
        return result;
    }
    result.sourceLanguage = detection->language;
    result.outcome = outcomeFor(*detection);
    return result;
}

Outcome BlockTranslator::outcomeFor(const Detection& detection) const {
    if (detection.language == settings_.targetLanguage) {
        return Outcome::AlreadyInTarget;
    }
    if (std::ranges::find(settings_.neverTranslate, detection.language) !=
        settings_.neverTranslate.end()) {
        return Outcome::NeverTranslate;
    }
    const LanguagePair pair{.source = detection.language, .target = settings_.targetLanguage};
    return translator_.supports(pair) ? Outcome::Translated : Outcome::NoModel;
}

bool BlockTranslator::translateLanguage(std::vector<TranslatedBlock>& blocks,
                                        const std::string& language, const std::stop_token& stop) {
    auto pending = blocksIn(blocks, language);
    std::vector<std::string> texts;
    texts.reserve(pending.size());
    for (const auto* block : pending) {
        texts.push_back(asOneParagraph(block->block.text));
    }
    const LanguagePair pair{.source = language, .target = settings_.targetLanguage};
    auto translations = translator_.translate(texts, pair, stop);
    if (translations.size() != pending.size()) {
        return false;
    }
    for (std::size_t index = 0; index < pending.size(); ++index) {
        recordTranslation(*pending[index], std::move(translations[index]));
    }
    return true;
}

}  // namespace screenlingo
