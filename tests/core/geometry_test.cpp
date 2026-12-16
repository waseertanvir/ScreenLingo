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

TEST(IntersectionTest, ReturnsTheOverlap) {
    const Rect first{.x = 0, .y = 0, .width = 100, .height = 50};
    const Rect second{.x = 80, .y = 30, .width = 50, .height = 50};

    EXPECT_EQ(intersection(first, second), (Rect{.x = 80, .y = 30, .width = 20, .height = 20}));
}

TEST(IntersectionTest, ReturnsNothingForRectanglesThatOnlyTouch) {
    const Rect first{.x = 0, .y = 0, .width = 100, .height = 50};
    const Rect touching{.x = 100, .y = 0, .width = 10, .height = 10};

    EXPECT_FALSE(intersection(first, touching).has_value());
}

TEST(RectTest, ContainsPointsInsideButNotOnTheExclusiveEdges) {
    const Rect rect{.x = 10, .y = 20, .width = 30, .height = 40};

    EXPECT_TRUE(rect.contains({.x = 10, .y = 20}));
    EXPECT_TRUE(rect.contains({.x = 39, .y = 59}));
    EXPECT_FALSE(rect.contains({.x = 40, .y = 30}));
    EXPECT_FALSE(rect.contains({.x = 20, .y = 60}));
}

TEST(RectTest, AreaDoesNotOverflowForLargeRectangles) {
    const Rect huge{.x = 0, .y = 0, .width = 100000, .height = 100000};

    EXPECT_EQ(huge.area(), 10000000000LL);
}

}  // namespace
}  // namespace screenlingo
