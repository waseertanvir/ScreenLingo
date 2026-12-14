#include "core/geometry.h"

#include <gtest/gtest.h>

namespace screenlingo {
namespace {

TEST(RectTest, RightAndBottomAreExclusiveEdges) {
    const Rect rect{.x = 10, .y = 20, .width = 30, .height = 40};

    EXPECT_EQ(rect.right(), 40);
    EXPECT_EQ(rect.bottom(), 60);
}

TEST(BoundingUnionTest, CoversBothRectangles) {
    const Rect first{.x = 10, .y = 10, .width = 10, .height = 10};
    const Rect second{.x = 30, .y = 5, .width = 5, .height = 30};

    EXPECT_EQ(boundingUnion(first, second), (Rect{.x = 10, .y = 5, .width = 25, .height = 30}));
}

}  // namespace
}  // namespace screenlingo
