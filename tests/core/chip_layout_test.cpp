#include "core/chip_layout.h"

#include <gtest/gtest.h>

#include <vector>

namespace screenlingo {
namespace {

const Rect kScreen{.x = 0, .y = 0, .width = 1920, .height = 1080};
constexpr Size kChip{.width = 300, .height = 40};

TranslatedBlock translatedAt(const Rect& bounds) {
    return TranslatedBlock{.block = {.text = "Hallo", .bounds = bounds, .confidence = 90.0F},
                           .sourceLanguage = "de",
                           .outcome = Outcome::Translated,
                           .translation = "Hello"};
}

TEST(PlaceChipTest, PutsTheChipDirectlyBelowTheText) {
    const Rect text{.x = 100, .y = 200, .width = 400, .height = 30};

    EXPECT_EQ(placeChip(text, kChip, kScreen),
              (Rect{.x = 100, .y = 230 + kChipGap, .width = 300, .height = 40}));
}

TEST(PlaceChipTest, FlipsAboveTheTextNearTheBottomOfTheScreen) {
    const Rect text{.x = 100, .y = 1050, .width = 400, .height = 20};

    EXPECT_EQ(placeChip(text, kChip, kScreen).y, 1050 - kChipGap - 40);
}

TEST(PlaceChipTest, StaysBelowWhenThereIsNoRoomAboveEither) {
    const Rect tallText{.x = 0, .y = 10, .width = 400, .height = 1060};

    EXPECT_EQ(placeChip(tallText, kChip, kScreen).y, 1070 + kChipGap);
}

TEST(PlaceChipTest, ShiftsLeftToStayOnScreen) {
    const Rect text{.x = 1800, .y = 200, .width = 100, .height = 30};

    EXPECT_EQ(placeChip(text, kChip, kScreen).x, 1920 - 300);
}

TEST(PlaceChipTest, RespectsMonitorsThatDoNotStartAtTheOrigin) {
    const Rect secondMonitor{.x = 1920, .y = 0, .width = 1280, .height = 1024};
    const Rect text{.x = 1900, .y = 100, .width = 100, .height = 20};

    EXPECT_EQ(placeChip(text, kChip, secondMonitor).x, 1920);
}

TEST(NearestBlockTest, PicksTheBlockClosestToThePointer) {
    const std::vector blocks{translatedAt({.x = 0, .y = 0, .width = 100, .height = 20}),
                             translatedAt({.x = 0, .y = 500, .width = 100, .height = 20})};

    EXPECT_EQ(nearestBlock(blocks, Point{.x = 50, .y = 480}), 1U);
}

TEST(NearestBlockTest, TreatsAPointerInsideABlockAsNearest) {
    const std::vector blocks{translatedAt({.x = 0, .y = 0, .width = 1000, .height = 400}),
                             translatedAt({.x = 300, .y = 410, .width = 10, .height = 10})};

    EXPECT_EQ(nearestBlock(blocks, Point{.x = 305, .y = 395}), 0U);
}

TEST(NearestBlockTest, ReturnsNothingWithoutAPointer) {
    const std::vector blocks{translatedAt({.x = 0, .y = 0, .width = 100, .height = 20})};

    EXPECT_FALSE(nearestBlock(blocks, std::nullopt).has_value());
}

TEST(BlocksWithChipsTest, KeepsOnlyTranslatedBlocks) {
    auto english = translatedAt({});
    english.outcome = Outcome::AlreadyInTarget;
    english.translation.clear();
    const std::vector blocks{translatedAt({}), english};

    EXPECT_EQ(blocksWithChips(blocks).size(), 1U);
}

}  // namespace
}  // namespace screenlingo
