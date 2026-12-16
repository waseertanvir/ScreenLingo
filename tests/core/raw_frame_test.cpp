#include "core/raw_frame.h"

#include <gtest/gtest.h>

#include <array>

namespace screenlingo {
namespace {

// A 2x2 frame with 2 padding bytes per row, in BGRx order:
//   (blue, green) / (red, white)
constexpr std::array<std::uint8_t, 20> BGRX_PIXELS{255, 0, 0,   0, 0,   255, 0,   0, 9, 9,  //
                                                   0,   0, 255, 0, 255, 255, 255, 0, 9, 9};

RawFrame bgrxFrame() {
    return RawFrame{.pixels = BGRX_PIXELS,
                    .width = 2,
                    .height = 2,
                    .bytesPerLine = 10,
                    .order = ChannelOrder::Bgrx};
}

constexpr Rgba BLUE{.red = 0, .green = 0, .blue = 255, .alpha = 255};
constexpr Rgba GREEN{.red = 0, .green = 255, .blue = 0, .alpha = 255};
constexpr Rgba RED{.red = 255, .green = 0, .blue = 0, .alpha = 255};
constexpr Rgba WHITE{.red = 255, .green = 255, .blue = 255, .alpha = 255};

TEST(CropToRgbaTest, ConvertsBgrxToOpaqueRgba) {
    const auto image = cropToRgba(bgrxFrame(), {.x = 0, .y = 0, .width = 2, .height = 2});

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->pixel(0, 0), BLUE);
    EXPECT_EQ(image->pixel(1, 0), GREEN);
    EXPECT_EQ(image->pixel(0, 1), RED);
    EXPECT_EQ(image->pixel(1, 1), WHITE);
}

TEST(CropToRgbaTest, KeepsRgbxChannelsInPlace) {
    auto frame = bgrxFrame();
    frame.order = ChannelOrder::Rgbx;

    const auto image = cropToRgba(frame, {.x = 0, .y = 0, .width = 1, .height = 1});

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->pixel(0, 0), RED);
}

TEST(CropToRgbaTest, CopiesOnlyTheRequestedArea) {
    const auto image = cropToRgba(bgrxFrame(), {.x = 1, .y = 1, .width = 1, .height = 1});

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->width(), 1);
    EXPECT_EQ(image->pixel(0, 0), WHITE);
}

TEST(CropToRgbaTest, ClipsAreasReachingPastTheFrame) {
    const auto image = cropToRgba(bgrxFrame(), {.x = 1, .y = -5, .width = 10, .height = 10});

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->width(), 1);
    EXPECT_EQ(image->height(), 2);
    EXPECT_EQ(image->pixel(0, 1), WHITE);
}

TEST(CropToRgbaTest, ReturnsNothingOutsideTheFrame) {
    EXPECT_FALSE(cropToRgba(bgrxFrame(), {.x = 5, .y = 5, .width = 2, .height = 2}).has_value());
}

}  // namespace
}  // namespace screenlingo
