#pragma once

#include <filesystem>
#include <memory>
#include <string>

#include "core/block_translator.h"
#include "engines/cld3/language_detector_impl.h"
#include "engines/tesseract/ocr_engine_impl.h"

namespace screenlingo {

struct EngineSettings {
    std::filesystem::path modelDirectory;
    std::string ocrModel = "script/Latin";
    TranslationSettings translation{};
};

// The OCR, language detection and translation engines, wired together.
// Loading the models takes a moment, so build it once and keep it.
class EngineSet {
public:
    explicit EngineSet(const EngineSettings& settings);

    [[nodiscard]] OcrEngine& ocr() { return ocr_; }
    [[nodiscard]] BlockTranslator& blockTranslator() { return blockTranslator_; }

private:
    tesseract::OcrEngineImpl ocr_;
    cld3::LanguageDetectorImpl detector_;
    std::unique_ptr<Translator> translator_;
    BlockTranslator blockTranslator_;
};

}  // namespace screenlingo
