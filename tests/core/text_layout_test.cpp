#include "core/text_layout.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace screenlingo {
namespace {

constexpr int kLineHeight = 20;

TextLine lineAt(std::string text, int x, int y, int width = 200, int height = kLineHeight) {
    return TextLine{.text = std::move(text),
                    .bounds = {.x = x, .y = y, .width = width, .height = height},
                    .confidence = 90.0F};
}

TEST(GroupLinesIntoBlocksTest, ReturnsNoBlocksForNoLines) {
    EXPECT_TRUE(groupLinesIntoBlocks({}).empty());
}

TEST(GroupLinesIntoBlocksTest, JoinsCloselyStackedLinesIntoOneBlock) {
    const std::vector lines{lineAt("first", 10, 100), lineAt("second", 12, 126)};

    const auto blocks = groupLinesIntoBlocks(lines);

    ASSERT_EQ(blocks.size(), 1U);
    EXPECT_EQ(blocks[0].text, "first\nsecond");
    EXPECT_EQ(blocks[0].bounds, (Rect{.x = 10, .y = 100, .width = 202, .height = 46}));
}

TEST(GroupLinesIntoBlocksTest, SplitsLinesSeparatedByALargeGap) {
    const std::vector lines{lineAt("first", 10, 100),
                            lineAt("second", 10, 100 + (3 * kLineHeight))};

    EXPECT_EQ(groupLinesIntoBlocks(lines).size(), 2U);
}

TEST(GroupLinesIntoBlocksTest, SplitsLinesThatDoNotOverlapHorizontally) {
    const std::vector lines{lineAt("left", 10, 100, 100), lineAt("right", 400, 124, 100)};

    EXPECT_EQ(groupLinesIntoBlocks(lines).size(), 2U);
}

TEST(GroupLinesIntoBlocksTest, SplitsAHeadingFromSmallerBodyText) {
    const std::vector lines{lineAt("Heading", 10, 100, 200, 40), lineAt("body", 10, 145)};

    EXPECT_EQ(groupLinesIntoBlocks(lines).size(), 2U);
}

TEST(GroupLinesIntoBlocksTest, ContinuesAnEarlierColumnAfterALineFromAnotherColumn) {
    const std::vector lines{lineAt("left one", 10, 100, 150), lineAt("right one", 400, 100, 150),
                            lineAt("left two", 10, 124, 150)};

    const auto blocks = groupLinesIntoBlocks(lines);

    ASSERT_EQ(blocks.size(), 2U);
    EXPECT_EQ(blocks[0].text, "left one\nleft two");
    EXPECT_EQ(blocks[1].text, "right one");
}

TEST(GroupLinesIntoBlocksTest, AveragesLineConfidence) {
    auto confident = lineAt("first", 10, 100);
    auto unsure = lineAt("second", 10, 124);
    confident.confidence = 90.0F;
    unsure.confidence = 60.0F;
    const std::vector lines{confident, unsure};

    EXPECT_FLOAT_EQ(groupLinesIntoBlocks(lines)[0].confidence, 75.0F);
}

TEST(JoinLineFragmentsTest, JoinsFragmentsSeparatedByAWordGap) {
    const std::vector fragments{lineAt("Rechner.", 590, 46, 71, 14),
                                lineAt("Zeile 0:", 61, 46, 64, 14),
                                lineAt("Die Übersetzung läuft", 135, 43, 445, 21)};

    const auto lines = joinLineFragments(fragments);

    ASSERT_EQ(lines.size(), 1U);
    EXPECT_EQ(lines[0].text, "Zeile 0: Die Übersetzung läuft Rechner.");
    EXPECT_EQ(lines[0].bounds, (Rect{.x = 61, .y = 43, .width = 600, .height = 21}));
}

TEST(JoinLineFragmentsTest, KeepsFragmentsSeparatedByAColumnGapApart) {
    const std::vector fragments{lineAt("main text", 60, 100, 600),
                                lineAt("sidebar", 1300, 100, 120)};

    EXPECT_EQ(joinLineFragments(fragments).size(), 2U);
}

TEST(JoinLineFragmentsTest, KeepsFragmentsOnDifferentRowsApart) {
    const std::vector fragments{lineAt("upper", 10, 100, 100), lineAt("lower", 115, 130, 100)};

    EXPECT_EQ(joinLineFragments(fragments).size(), 2U);
}

TEST(JoinLineFragmentsTest, ReturnsLinesTopToBottom) {
    const std::vector fragments{lineAt("lower", 10, 300), lineAt("upper", 400, 100)};

    const auto lines = joinLineFragments(fragments);

    ASSERT_EQ(lines.size(), 2U);
    EXPECT_EQ(lines[0].text, "upper");
    EXPECT_EQ(lines[1].text, "lower");
}

TEST(AssembleBlocksTest, BuildsParagraphFromFragmentsInAnyOrder) {
    const std::vector fragments{lineAt("screen private", 80, 124, 150),
                                lineAt("Offline", 10, 100, 80), lineAt("your", 10, 124, 60),
                                lineAt("translation keeps", 100, 100, 180)};

    const auto blocks = assembleBlocks(fragments);

    ASSERT_EQ(blocks.size(), 1U);
    EXPECT_EQ(blocks[0].text, "Offline translation keeps\nyour screen private");
}

}  // namespace
}  // namespace screenlingo
