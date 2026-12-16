#include "engines/tesseract/ocr_engine_impl.h"

#include <tesseract/baseapi.h>
#include <tesseract/ocrclass.h>
#include <tesseract/resultiterator.h>

#include <stdexcept>

#include "core/text.h"
#include "core/text_layout.h"

namespace screenlingo::tesseract {

namespace {

// Page layout analysis assumes a printed page and merges unrelated screen
// areas, losing text. Sparse mode keeps them apart but splits lines at wide word
// gaps, so core reassembles lines and blocks from the fragments.
constexpr auto PAGE_SEGMENTATION = ::tesseract::PSM_SPARSE_TEXT;
constexpr auto LINE_LEVEL = ::tesseract::RIL_TEXTLINE;

// Screens rarely carry DPI metadata; without a hint Tesseract guesses 70 and warns.
constexpr int SCREEN_DPI = 96;

#ifdef _WIN32
constexpr const char* NULL_DEVICE = "NUL";
#else
constexpr const char* NULL_DEVICE = "/dev/null";
#endif

bool isStopRequested(void* stopToken, int /*wordsRecognized*/) {
    return static_cast<const std::stop_token*>(stopToken)->stop_requested();
}

// Tesseract keeps the page image and its results until cleared. Clearing after
// every scan keeps idle memory down and leaves no screen content behind.
class PageScope {
public:
    explicit PageScope(::tesseract::TessBaseAPI& api) : api_(api) {}
    ~PageScope() { api_.Clear(); }

    PageScope(const PageScope&) = delete;
    PageScope& operator=(const PageScope&) = delete;
    PageScope(PageScope&&) = delete;
    PageScope& operator=(PageScope&&) = delete;

private:
    ::tesseract::TessBaseAPI& api_;
};

std::string readText(const ::tesseract::ResultIterator& iterator) {
    // Tesseract allocates the text with new[].
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    const std::unique_ptr<char[]> text{iterator.GetUTF8Text(LINE_LEVEL)};
    return text ? std::string{trimWhitespace(text.get())} : std::string{};
}

Rect readBounds(const ::tesseract::ResultIterator& iterator) {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    iterator.BoundingBox(LINE_LEVEL, &left, &top, &right, &bottom);
    return Rect{.x = left, .y = top, .width = right - left, .height = bottom - top};
}

std::optional<TextLine> readLine(const ::tesseract::ResultIterator& iterator) {
    auto text = readText(iterator);
    if (text.empty()) {
        return std::nullopt;
    }
    return TextLine{.text = std::move(text),
                    .bounds = readBounds(iterator),
                    .confidence = iterator.Confidence(LINE_LEVEL)};
}

}  // namespace

OcrEngineImpl::OcrEngineImpl(const OcrModel& model)
    : api_(std::make_unique<::tesseract::TessBaseAPI>()) {
    loadModel(model);
    keepDiagnosticsOffDisk();
}

OcrEngineImpl::~OcrEngineImpl() = default;

std::vector<TextBlock> OcrEngineImpl::recognize(const ImageView& image, std::stop_token stop) {
    if (stop.stop_requested()) {
        return {};
    }
    const PageScope page{*api_};
    setImage(image);
    if (!runRecognition(stop)) {
        return {};
    }
    return assembleBlocks(collectLineFragments());
}

void OcrEngineImpl::loadModel(const OcrModel& model) {
    const auto directory = model.directory.string();
    if (api_->Init(directory.c_str(), model.name.c_str(), ::tesseract::OEM_LSTM_ONLY) != 0) {
        throw std::runtime_error("cannot load OCR model '" + model.name + "' from " + directory);
    }
}

void OcrEngineImpl::keepDiagnosticsOffDisk() {
    api_->SetVariable("debug_file", NULL_DEVICE);
}

void OcrEngineImpl::setImage(const ImageView& image) {
    api_->SetImage(image.pixels.data(), image.width, image.height, BYTES_PER_PIXEL,
                   image.bytesPerLine);
    api_->SetSourceResolution(SCREEN_DPI);
    api_->SetPageSegMode(PAGE_SEGMENTATION);
}

bool OcrEngineImpl::runRecognition(std::stop_token& stop) {
    ::tesseract::ETEXT_DESC monitor;
    monitor.cancel = &isStopRequested;
    monitor.cancel_this = &stop;
    const bool succeeded = api_->Recognize(&monitor) == 0;
    return succeeded && !stop.stop_requested();
}

std::vector<TextLine> OcrEngineImpl::collectLineFragments() {
    std::vector<TextLine> lines;
    const std::unique_ptr<::tesseract::ResultIterator> iterator{api_->GetIterator()};
    if (!iterator) {
        return lines;
    }
    do {
        if (auto line = readLine(*iterator)) {
            lines.push_back(std::move(*line));
        }
    } while (iterator->Next(LINE_LEVEL));
    return lines;
}

}  // namespace screenlingo::tesseract
