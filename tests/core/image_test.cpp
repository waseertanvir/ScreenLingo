#include "core/image.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace screenlingo {
namespace {

constexpr Rgba TEAL{.red = 0, .green = 128, .blue = 128, .alpha = 255};

TEST(ImageTest, StartsFullyTransparentBlack) {
    const Image image{3, 2};

    EXPECT_EQ(image.pixel(2, 1), Rgba{});
}

TEST(ImageTest, StoresAPixelWhereItWasSet) {
    Image image{3, 2};

    image.setPixel(1, 1, TEAL);

    EXPECT_EQ(image.pixel(1, 1), TEAL);
    EXPECT_EQ(image.pixel(0, 1), Rgba{});
}

TEST(ImageTest, ViewDescribesTightlyPackedRgbaRows) {
    const Image image{3, 2};

    const auto view = image.view();

    EXPECT_EQ(view.width, 3);
    EXPECT_EQ(view.height, 2);
    EXPECT_EQ(view.bytesPerLine, 3 * BYTES_PER_PIXEL);
    EXPECT_EQ(view.pixels.size(), 24U);  // 3 x 2 pixels, 4 bytes each
}

TEST(ImageTest, ViewLaysOutPixelsAsRgbaBytes) {
    Image image{2, 1};
    image.setPixel(1, 0, TEAL);

    const auto pixels = image.view().pixels;

    EXPECT_EQ(pixels[4], TEAL.red);
    EXPECT_EQ(pixels[5], TEAL.green);
    EXPECT_EQ(pixels[6], TEAL.blue);
    EXPECT_EQ(pixels[7], TEAL.alpha);
}

TEST(ImageTest, RejectsEmptySize) {
    EXPECT_THROW(Image(0, 5), std::invalid_argument);
}

TEST(ImageTest, RejectsPixelOutsideBounds) {
    const Image image{3, 2};

    EXPECT_THROW((void)image.pixel(3, 0), std::out_of_range);
}

}  // namespace
}  // namespace screenlingo
