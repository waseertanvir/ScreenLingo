#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "core/ocr_engine.h"

namespace tesseract {
class TessBaseAPI;
class ResultIterator;
}  // namespace tesseract

namespace screenlingo::tesseract {

struct OcrModel {
    std::filesystem::path directory;
    std::string name;  // e.g. "script/Latin"
};

class OcrEngineImpl final : public OcrEngine {
public:
    explicit OcrEngineImpl(const OcrModel& model);
    ~OcrEngineImpl() override;

    OcrEngineImpl(const OcrEngineImpl&) = delete;
    OcrEngineImpl& operator=(const OcrEngineImpl&) = delete;
    OcrEngineImpl(OcrEngineImpl&&) = delete;
    OcrEngineImpl& operator=(OcrEngineImpl&&) = delete;

    std::vector<TextBlock> recognize(const ImageView& image, std::stop_token stop) override;

private:
    void loadModel(const OcrModel& model);
    void keepDiagnosticsOffDisk();
    void setImage(const ImageView& image);
    bool runRecognition(std::stop_token& stop);
    std::vector<TextLine> collectLineFragments();

    std::unique_ptr<::tesseract::TessBaseAPI> api_;
};

}  // namespace screenlingo::tesseract
