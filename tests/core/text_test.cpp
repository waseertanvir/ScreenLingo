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

}  // namespace
}  // namespace screenlingo
