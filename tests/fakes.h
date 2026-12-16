#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/language_detector.h"
#include "core/translator.h"

namespace screenlingo::test {

// Detects languages from a fixed table of texts.
class FakeLanguageDetector final : public LanguageDetector {
public:
    void add(std::string text, Detection detection) {
        detections_.emplace(std::move(text), std::move(detection));
    }

    std::optional<Detection> detect(std::string_view text) override {
        const auto found = detections_.find(std::string{text});
        if (found == detections_.end()) {
            return std::nullopt;
        }
        return found->second;
    }

private:
    std::map<std::string, Detection> detections_;
};

// "Translates" by tagging each text with the pair, and records every batch.
class FakeTranslator final : public Translator {
public:
    void supportPair(const LanguagePair& pair) {
        supported_.insert(pair.source + ">" + pair.target);
    }

    [[nodiscard]] bool supports(const LanguagePair& pair) const override {
        return supported_.contains(pair.source + ">" + pair.target);
    }

    std::vector<std::string> translate(std::span<const std::string> texts, const LanguagePair& pair,
                                       std::stop_token stop) override {
        batches.emplace_back(texts.begin(), texts.end());
        if (stop.stop_requested()) {
            return {};
        }
        std::vector<std::string> translations;
        for (const auto& text : texts) {
            translations.push_back("[" + pair.source + ">" + pair.target + "] " + text);
        }
        return translations;
    }

    std::vector<std::vector<std::string>> batches;

private:
    std::set<std::string> supported_;
};

}  // namespace screenlingo::test
