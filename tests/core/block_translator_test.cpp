#include "core/block_translator.h"

#include <gtest/gtest.h>

#include <vector>

#include "fakes.h"

namespace screenlingo {
namespace {

TextBlock blockWith(std::string text) {
    return TextBlock{.text = std::move(text), .bounds = {}, .confidence = 90.0F};
}

Detection sure(std::string language) {
    return Detection{.language = std::move(language), .probability = 0.99F, .reliable = true};
}

class BlockTranslatorTest : public ::testing::Test {
protected:
    BlockTranslatorTest() {
        translator.supportPair({.source = "de", .target = "en"});
        translator.supportPair({.source = "fr", .target = "en"});
    }

    std::vector<TranslatedBlock> translate(const std::vector<TextBlock>& blocks,
                                           TranslationSettings settings = {}) {
        BlockTranslator blockTranslator{detector, translator, std::move(settings)};
        return blockTranslator.translate(blocks, std::stop_token{});
    }

    test::FakeLanguageDetector detector;
    test::FakeTranslator translator;
};

TEST_F(BlockTranslatorTest, TranslatesForeignTextIntoTheTarget) {
    detector.add("Hallo Welt", sure("de"));

    const auto results = translate({blockWith("Hallo Welt")});

    ASSERT_EQ(results.size(), 1U);
    EXPECT_EQ(results[0].outcome, Outcome::Translated);
    EXPECT_EQ(results[0].sourceLanguage, "de");
    EXPECT_EQ(results[0].translation, "[de>en] Hallo Welt");
}

TEST_F(BlockTranslatorTest, LeavesTextAlreadyInTheTargetAlone) {
    detector.add("Hello", sure("en"));

    const auto results = translate({blockWith("Hello")});

    EXPECT_EQ(results[0].outcome, Outcome::AlreadyInTarget);
    EXPECT_TRUE(results[0].translation.empty());
    EXPECT_TRUE(translator.batches.empty());
}

TEST_F(BlockTranslatorTest, SkipsLanguagesTheUserNeverWantsTranslated) {
    detector.add("Bonjour", sure("fr"));

    const auto results =
        translate({blockWith("Bonjour")}, TranslationSettings{.neverTranslate = {"fr"}});

    EXPECT_EQ(results[0].outcome, Outcome::NeverTranslate);
    EXPECT_TRUE(translator.batches.empty());
}

TEST_F(BlockTranslatorTest, ReportsLanguagesWithoutAModel) {
    detector.add("こんにちは", sure("ja"));

    const auto results = translate({blockWith("こんにちは")});

    EXPECT_EQ(results[0].outcome, Outcome::NoModel);
    EXPECT_EQ(results[0].sourceLanguage, "ja");
}

TEST_F(BlockTranslatorTest, TreatsUncertainDetectionAsUnknown) {
    detector.add("OK", Detection{.language = "de", .probability = 0.4F, .reliable = false});

    const auto results = translate({blockWith("OK")});

    EXPECT_EQ(results[0].outcome, Outcome::UnknownLanguage);
    EXPECT_TRUE(results[0].sourceLanguage.empty());
}

TEST_F(BlockTranslatorTest, TreatsUndetectableTextAsUnknown) {
    const auto results = translate({blockWith("1234")});

    EXPECT_EQ(results[0].outcome, Outcome::UnknownLanguage);
}

TEST_F(BlockTranslatorTest, JoinsWrappedLinesBeforeDetectingAndTranslating) {
    detector.add("Hallo schöne Welt", sure("de"));

    const auto results = translate({blockWith("Hallo schöne\nWelt")});

    EXPECT_EQ(results[0].translation, "[de>en] Hallo schöne Welt");
}

TEST_F(BlockTranslatorTest, TranslatesEachLanguageInOneBatch) {
    detector.add("Eins", sure("de"));
    detector.add("Un", sure("fr"));
    detector.add("Zwei", sure("de"));

    const auto results = translate({blockWith("Eins"), blockWith("Un"), blockWith("Zwei")});

    ASSERT_EQ(translator.batches.size(), 2U);
    EXPECT_EQ(translator.batches[0], (std::vector<std::string>{"Eins", "Zwei"}));
    EXPECT_EQ(translator.batches[1], (std::vector<std::string>{"Un"}));
    EXPECT_EQ(results[1].translation, "[fr>en] Un");
    EXPECT_EQ(results[2].translation, "[de>en] Zwei");
}

TEST_F(BlockTranslatorTest, ReturnsNothingWhenStopWasRequested) {
    detector.add("Hallo", sure("de"));
    BlockTranslator blockTranslator{detector, translator, {}};
    std::stop_source stopSource;  // NOLINT(misc-const-correctness)
    stopSource.request_stop();

    const std::vector<TextBlock> blocks{blockWith("Hallo")};

    EXPECT_TRUE(blockTranslator.translate(blocks, stopSource.get_token()).empty());
}

}  // namespace
}  // namespace screenlingo
