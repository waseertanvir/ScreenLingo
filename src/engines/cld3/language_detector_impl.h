#pragma once

#include <memory>

#include "core/language_detector.h"

namespace chrome_lang_id {
class NNetLanguageIdentifier;
}  // namespace chrome_lang_id

namespace screenlingo::cld3 {

class LanguageDetectorImpl final : public LanguageDetector {
public:
    LanguageDetectorImpl();
    ~LanguageDetectorImpl() override;

    LanguageDetectorImpl(const LanguageDetectorImpl&) = delete;
    LanguageDetectorImpl& operator=(const LanguageDetectorImpl&) = delete;
    LanguageDetectorImpl(LanguageDetectorImpl&&) = delete;
    LanguageDetectorImpl& operator=(LanguageDetectorImpl&&) = delete;

    std::optional<Detection> detect(std::string_view text) override;

private:
    std::unique_ptr<chrome_lang_id::NNetLanguageIdentifier> identifier_;
};

}  // namespace screenlingo::cld3
