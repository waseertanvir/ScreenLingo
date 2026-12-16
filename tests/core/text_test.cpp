#include "core/text.h"

#include <gtest/gtest.h>

namespace screenlingo {
namespace {

TEST(TrimWhitespaceTest, RemovesLeadingAndTrailingWhitespace) {
    EXPECT_EQ(trimWhitespace("\n  Hello world \t\n"), "Hello world");
}

TEST(TrimWhitespaceTest, KeepsInnerWhitespace) {
    EXPECT_EQ(trimWhitespace("first line\nsecond line"), "first line\nsecond line");
}

TEST(TrimWhitespaceTest, ReturnsEmptyForOnlyWhitespace) {
    EXPECT_EQ(trimWhitespace(" \n\t "), "");
}

TEST(CountLettersTest, CountsAsciiLettersOnly) {
    EXPECT_EQ(countLetters("825 Comments!"), 8U);
}

TEST(CountLettersTest, CountsLettersOfOtherScripts) {
    EXPECT_EQ(countLetters("Übersetzung"), 11U);
    EXPECT_EQ(countLetters("翻译"), 2U);
    EXPECT_EQ(countLetters("Привет"), 6U);
}

TEST(CountLettersTest, IgnoresPunctuationSymbolsAndIcons) {
    EXPECT_EQ(countLetters("— © … → ★"), 0U);
    EXPECT_EQ(countLetters("\uE001\uF8FF"), 0U);  // icon-font code points
}

TEST(CountLettersTest, SurvivesTruncatedSequences) {
    EXPECT_EQ(countLetters("ab\xE2\x80"), 2U);
}

TEST(SameWordingTest, IgnoresCaseSpacingAndPunctuation) {
    EXPECT_TRUE(sameWording("825 Comments", "825 comments."));
    EXPECT_TRUE(sameWording("Description", "  Description"));
}

TEST(SameWordingTest, NoticesRealChanges) {
    EXPECT_FALSE(sameWording("Guardar cambios", "Save changes"));
}

}  // namespace
}  // namespace screenlingo
