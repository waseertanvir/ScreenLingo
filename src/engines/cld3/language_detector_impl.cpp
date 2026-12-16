#include "engines/cld3/language_detector_impl.h"

#include <cld3/nnet_language_identifier.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <utility>

namespace screenlingo::cld3 {

namespace {

// CLD3 reads at most this much text; more only costs time.
constexpr int MAX_BYTES_TO_CONSIDER = 1000;

// The value of NNetLanguageIdentifier::kUnknown, kept as a string_view.
constexpr std::string_view UNKNOWN_LANGUAGE = "und";

// CLD3 uses a few legacy or broader codes; translation models use these.
constexpr std::array<std::pair<std::string_view, std::string_view>, 4> MODEL_LANGUAGE_CODES{{
    {"iw", "he"},
    {"fil", "tl"},
    {"no", "nb"},
    {"zh", "zh-Hans"},
}};

std::string toModelLanguageCode(const std::string& cld3Code) {
    for (const auto& [cld3, model] : MODEL_LANGUAGE_CODES) {
        if (cld3Code == cld3) {
            return std::string{model};
        }
    }
    return cld3Code;
}

// CLD3 guesses a language even for digits and punctuation. Bytes above ASCII
// are counted as letters, since every non-Latin script lives there.
bool containsLetters(std::string_view text) {
    return std::ranges::any_of(text, [](char character) {
        const auto byte = static_cast<unsigned char>(character);
        return byte >= 0x80 || std::isalpha(byte) != 0;
    });
}

}  // namespace

LanguageDetectorImpl::LanguageDetectorImpl()
    : identifier_(
          std::make_unique<chrome_lang_id::NNetLanguageIdentifier>(0, MAX_BYTES_TO_CONSIDER)) {}

LanguageDetectorImpl::~LanguageDetectorImpl() = default;

std::optional<Detection> LanguageDetectorImpl::detect(std::string_view text) {
    if (!containsLetters(text)) {
        return std::nullopt;
    }
    const auto result = identifier_->FindLanguage(std::string{text});
    if (result.language == UNKNOWN_LANGUAGE) {
        return std::nullopt;
    }
    return Detection{.language = toModelLanguageCode(result.language),
                     .probability = result.probability,
                     .reliable = result.is_reliable};
}

}  // namespace screenlingo::cld3
