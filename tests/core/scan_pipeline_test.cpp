#include "core/scan_pipeline.h"

#include <gtest/gtest.h>

#include <vector>

#include "fakes.h"

namespace screenlingo {
namespace {

// Reports a fixed active window, or none.
class FakeWindowTracker final : public WindowTracker {
public:
    std::optional<WindowInfo> activeWindow() override { return window; }

    std::optional<WindowInfo> window;
};

// Captures blank images at twice the logical resolution, like a 200% display.
class FakeScreenCapture final : public ScreenCapture {
public:
    [[nodiscard]] std::vector<Rect> monitors() const override { return {monitor}; }

    std::optional<CapturedImage> capture(const Rect& area, std::stop_token /*stop*/) override {
        capturedAreas.push_back(area);
        return CapturedImage{.image = Image{area.width * 2, area.height * 2}, .area = area};
    }

    Rect monitor{.x = 0, .y = 0, .width = 1920, .height = 1080};
    std::vector<Rect> capturedAreas;
};

// Finds the same blocks in every image, in image pixels.
class FakeOcrEngine final : public OcrEngine {
public:
    std::vector<TextBlock> recognize(const ImageView& /*image*/,
                                     std::stop_token /*stop*/) override {
        return blocks;
    }

    std::vector<TextBlock> blocks;
};

class ScanPipelineTest : public ::testing::Test {
protected:
    ScanPipelineTest() {
        translator.supportPair({.source = "de", .target = "en"});
        detector.add("Hallo", Detection{.language = "de", .probability = 0.99F, .reliable = true});
        ocr.blocks = {TextBlock{.text = "Hallo",
                                .bounds = {.x = 20, .y = 40, .width = 100, .height = 30},
                                .confidence = 95.0F}};
    }

    std::optional<ScanResult> scan() {
        ScanPipeline pipeline{windows, capture, ocr, blockTranslator};
        return pipeline.scan(std::stop_token{});
    }

    FakeWindowTracker windows;
    FakeScreenCapture capture;
    FakeOcrEngine ocr;
    test::FakeLanguageDetector detector;
    test::FakeTranslator translator;
    BlockTranslator blockTranslator{detector, translator, {}};
};

TEST_F(ScanPipelineTest, ScansTheActiveWindow) {
    windows.window = WindowInfo{.appId = "org.example.Editor",
                                .bounds = {.x = 100, .y = 200, .width = 640, .height = 480}};

    const auto result = scan();

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(capture.capturedAreas,
              (std::vector<Rect>{{.x = 100, .y = 200, .width = 640, .height = 480}}));
    ASSERT_TRUE(result->window.has_value());
    EXPECT_EQ(result->window->appId, "org.example.Editor");
}

TEST_F(ScanPipelineTest, ScansTheFirstMonitorWhenTheActiveWindowIsUnknown) {
    const auto result = scan();

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(result->window.has_value());
    EXPECT_EQ(capture.capturedAreas.front(), capture.monitor);
}

TEST_F(ScanPipelineTest, MapsBlockBoundsFromImagePixelsToScreenCoordinates) {
    windows.window =
        WindowInfo{.appId = "app", .bounds = {.x = 100, .y = 200, .width = 640, .height = 480}};

    const auto result = scan();

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->blocks.size(), 1U);
    // Half the image coordinates (200% display), offset by the window position.
    EXPECT_EQ(result->blocks[0].block.bounds,
              (Rect{.x = 110, .y = 220, .width = 50, .height = 15}));
}

TEST_F(ScanPipelineTest, TranslatesRecognizedText) {
    const auto result = scan();

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->blocks[0].translation, "[de>en] Hallo");
}

TEST_F(ScanPipelineTest, ReturnsNothingWhenStopWasRequested) {
    ScanPipeline pipeline{windows, capture, ocr, blockTranslator};
    std::stop_source stopSource;  // NOLINT(misc-const-correctness)
    stopSource.request_stop();

    EXPECT_FALSE(pipeline.scan(stopSource.get_token()).has_value());
}

}  // namespace
}  // namespace screenlingo
