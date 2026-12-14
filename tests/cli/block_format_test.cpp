#include "cli/block_format.h"

#include <gtest/gtest.h>

#include <vector>

namespace screenlingo::cli {
namespace {

TEST(FormatBlocksTest, SaysSoWhenThereIsNoText) {
    EXPECT_EQ(formatBlocks({}), "no text found\n");
}

TEST(FormatBlocksTest, PrintsBoxAndRoundedConfidenceAboveIndentedText) {
    const std::vector<TextBlock> blocks{{.text = "Hello\nworld",
                                         .bounds = {.x = 1, .y = 2, .width = 30, .height = 40},
                                         .confidence = 91.6F}};

    EXPECT_EQ(formatBlocks(blocks),
              "block 1  x=1 y=2 w=30 h=40  confidence=92\n"
              "  Hello\n"
              "  world\n");
}

TEST(FormatBlocksTest, NumbersBlocksAndSeparatesThemWithABlankLine) {
    const std::vector<TextBlock> blocks{{.text = "one", .bounds = {}, .confidence = 0.0F},
                                        {.text = "two", .bounds = {}, .confidence = 0.0F}};

    EXPECT_EQ(formatBlocks(blocks),
              "block 1  x=0 y=0 w=0 h=0  confidence=0\n"
              "  one\n"
              "\n"
              "block 2  x=0 y=0 w=0 h=0  confidence=0\n"
              "  two\n");
}

}  // namespace
}  // namespace screenlingo::cli
