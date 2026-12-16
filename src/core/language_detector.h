#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace screenlingo {

struct Detection {
    std::string language;
    float probability = 0.0F;
    bool reliable = false;
};

class LanguageDetector {
public:
    LanguageDetector() = default;
    LanguageDetector(const LanguageDetector&) = delete;
    LanguageDetector& operator=(const LanguageDetector&) = delete;
    LanguageDetector(LanguageDetector&&) = delete;
    LanguageDetector& operator=(LanguageDetector&&) = delete;
    virtual ~LanguageDetector() = default;

    // Returns nothing when the language cannot be determined.
    virtual std::optional<Detection> detect(std::string_view text) = 0;
};

}  // namespace screenlingo
