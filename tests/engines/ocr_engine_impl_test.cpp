#include "engines/tesseract/ocr_engine_impl.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "engines/leptonica/image_file.h"
#include "test_paths.h"

namespace screenlingo::tesseract {
namespace {

const OcrModel kLatin{.directory = test::modelDirectory() / "tesseract", .name = "script/Latin"};

bool contains(const Rect& outer, const Rect& inner) {
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

class OcrEngineImplTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (!std::filesystem::exists(kLatin.directory / (kLatin.name + ".traineddata"))) {
            GTEST_SKIP() << "Latin model missing; run scripts/setup_models.cmake";
        }
    }
};

TEST_F(OcrEngineImplTest, FindsEachSeparatedParagraphAsItsOwnBlock) {
    OcrEngineImpl ocr{kLatin};
    const auto image = leptonica::loadImageFile(test::fixture("two_blocks.png"));

    const auto blocks = ocr.recognize(image.view(), std::stop_token{});

    ASSERT_EQ(blocks.size(), 2U);
    EXPECT_EQ(blocks[0].text, "The quick brown fox jumps");
    EXPECT_EQ(blocks[1].text, "Le renard brun saute");
}

TEST_F(OcrEngineImplTest, KeepsTheLinesOfOneParagraphTogether) {
    OcrEngineImpl ocr{kLatin};
    const auto image = leptonica::loadImageFile(test::fixture("paragraph.png"));

    const auto blocks = ocr.recognize(image.view(), std::stop_token{});

    ASSERT_EQ(blocks.size(), 1U);
    EXPECT_EQ(blocks[0].text, "Offline translation keeps\nyour screen private");
}

TEST_F(OcrEngineImplTest, ReportsBoundsAroundTheDrawnText) {
    OcrEngineImpl ocr{kLatin};
    const auto image = leptonica::loadImageFile(test::fixture("two_blocks.png"));
    // Fixture text is drawn on baselines y=70 (left) and y=260 (right half).
    const Rect topLeftArea{.x = 30, .y = 30, .width = 450, .height = 60};
    const Rect bottomRightArea{.x = 470, .y = 220, .width = 430, .height = 60};

    const auto blocks = ocr.recognize(image.view(), std::stop_token{});

    ASSERT_EQ(blocks.size(), 2U);
    EXPECT_TRUE(contains(topLeftArea, blocks[0].bounds));
    EXPECT_TRUE(contains(bottomRightArea, blocks[1].bounds));
    EXPECT_GT(blocks[0].confidence, 80.0F);
}

TEST_F(OcrEngineImplTest, ReturnsNothingForABlankImage) {
    OcrEngineImpl ocr{kLatin};
    const auto image = leptonica::loadImageFile(test::fixture("blank.png"));

    EXPECT_TRUE(ocr.recognize(image.view(), std::stop_token{}).empty());
}

TEST_F(OcrEngineImplTest, ReturnsNothingWhenStopWasRequested) {
    OcrEngineImpl ocr{kLatin};
    const auto image = leptonica::loadImageFile(test::fixture("two_blocks.png"));
    // The standard declares request_stop() non-const; only libstdc++ marks it const.
    // NOLINTNEXTLINE(misc-const-correctness)
    std::stop_source stopSource;
    stopSource.request_stop();

    EXPECT_TRUE(ocr.recognize(image.view(), stopSource.get_token()).empty());
}

TEST_F(OcrEngineImplTest, CanRecognizeAgainAfterAPreviousPage) {
    OcrEngineImpl ocr{kLatin};
    const auto blank = leptonica::loadImageFile(test::fixture("blank.png"));
    const auto text = leptonica::loadImageFile(test::fixture("two_blocks.png"));

    (void)ocr.recognize(text.view(), std::stop_token{});
    (void)ocr.recognize(blank.view(), std::stop_token{});

    EXPECT_EQ(ocr.recognize(text.view(), std::stop_token{}).size(), 2U);
}

TEST(OcrEngineImplLoadTest, ThrowsForUnknownModel) {
    const OcrModel missing{.directory = test::modelDirectory() / "tesseract",
                           .name = "no_such_model"};

    EXPECT_THROW(OcrEngineImpl{missing}, std::runtime_error);
}

}  // namespace
}  // namespace screenlingo::tesseract
