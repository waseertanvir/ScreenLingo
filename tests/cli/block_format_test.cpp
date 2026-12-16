#include "cli/block_format.h"

#include <gtest/gtest.h>

#include <vector>

namespace screenlingo::cli {
namespace {

TranslatedBlock translatedBlock(std::string text, std::string language, Outcome outcome,
                                std::string translation = {}) {
    return TranslatedBlock{.block = {.text = std::move(text),
                                     .bounds = {.x = 1, .y = 2, .width = 30, .height = 40},
                                     .confidence = 91.6F},
                           .sourceLanguage = std::move(language),
                           .outcome = outcome,
                           .translation = std::move(translation)};
}

TEST(FormatBlocksTest, SaysSoWhenThereIsNoText) {
    EXPECT_EQ(formatBlocks({}), "no text found\n");
}

TEST(FormatBlocksTest, PrintsBoxLanguageTextAndTranslation) {
    const std::vector blocks{
        translatedBlock("Hallo\nWelt", "de", Outcome::Translated, "Hello world")};

    EXPECT_EQ(formatBlocks(blocks),
              "block 1  x=1 y=2 w=30 h=40  confidence=92  language=de\n"
              "  Hallo\n"
              "  Welt\n"
              "  => Hello world\n");
}

TEST(FormatBlocksTest, ExplainsWhyABlockWasNotTranslated) {
    const std::vector blocks{translatedBlock("Hi", "en", Outcome::AlreadyInTarget),
                             translatedBlock("Salut", "fr", Outcome::NeverTranslate),
                             translatedBlock("やあ", "ja", Outcome::NoModel),
                             translatedBlock("42", "", Outcome::UnknownLanguage)};

    const auto output = formatBlocks(blocks);

    EXPECT_NE(output.find("language=en, already in target language\n  Hi\n"), std::string::npos);
    EXPECT_NE(output.find("language=fr, never translated\n  Salut\n"), std::string::npos);
    EXPECT_NE(output.find("language=ja, no model installed\n"), std::string::npos);
    EXPECT_NE(output.find("language unknown\n  42\n"), std::string::npos);
    EXPECT_EQ(output.find("=>"), std::string::npos);
}

TEST(FormatBlocksTest, NumbersBlocksAndSeparatesThemWithABlankLine) {
    const std::vector blocks{translatedBlock("one", "en", Outcome::AlreadyInTarget),
                             translatedBlock("two", "en", Outcome::AlreadyInTarget)};

    const auto output = formatBlocks(blocks);

    EXPECT_NE(output.find("block 1 "), std::string::npos);
    EXPECT_NE(output.find("  one\n\nblock 2 "), std::string::npos);
}

}  // namespace
}  // namespace screenlingo::cli
