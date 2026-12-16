#include "engines/cld3/language_detector_impl.h"

#include <gtest/gtest.h>

namespace screenlingo::cld3 {
namespace {

TEST(LanguageDetectorImplTest, DetectsGermanSentence) {
    LanguageDetectorImpl detector;

    const auto detection =
        detector.detect("Bitte speichern Sie Ihre Änderungen, bevor Sie das Fenster schließen.");

    ASSERT_TRUE(detection.has_value());
    EXPECT_EQ(detection->language, "de");
    EXPECT_TRUE(detection->reliable);
    EXPECT_GT(detection->probability, 0.9F);
}

TEST(LanguageDetectorImplTest, UsesTranslationModelCodeForChinese) {
    LanguageDetectorImpl detector;

    const auto detection = detector.detect("翻译完全在这台计算机上本地运行。");

    ASSERT_TRUE(detection.has_value());
    EXPECT_EQ(detection->language, "zh-Hans");
}

TEST(LanguageDetectorImplTest, ReturnsNothingForTextWithoutLetters) {
    LanguageDetectorImpl detector;

    EXPECT_FALSE(detector.detect("").has_value());
    EXPECT_FALSE(detector.detect("12:45 - 3.5%").has_value());
}

}  // namespace
}  // namespace screenlingo::cld3
