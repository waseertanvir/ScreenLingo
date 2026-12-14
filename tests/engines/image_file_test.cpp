#include "engines/leptonica/image_file.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "test_paths.h"

namespace screenlingo::leptonica {
namespace {

TEST(LoadImageFileTest, DecodesSizeAndColors) {
    const auto image = loadImageFile(test::fixture("two_pixels.png"));

    EXPECT_EQ(image.width(), 2);
    EXPECT_EQ(image.height(), 1);
    EXPECT_EQ(image.pixel(0, 0), (Rgba{.red = 255, .green = 0, .blue = 0, .alpha = 255}));
    EXPECT_EQ(image.pixel(1, 0), (Rgba{.red = 0, .green = 0, .blue = 255, .alpha = 255}));
}

TEST(LoadImageFileTest, ThrowsForMissingFile) {
    EXPECT_THROW((void)loadImageFile(test::fixture("does_not_exist.png")), std::runtime_error);
}

}  // namespace
}  // namespace screenlingo::leptonica
