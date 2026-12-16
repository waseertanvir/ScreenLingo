#include "ui/overlay_impl.h"

#include <QCursor>
#include <QMetaObject>

#include <algorithm>

#include "core/chip_layout.h"

namespace screenlingo::ui {

namespace {

bool showsBlock(const ChipWindow& chip, const TranslatedBlock& block) {
    return chip.textBlock() == block.block.bounds &&
           chip.translation() == QString::fromStdString(block.translation);
}

Rect toRect(const QRect& rect) {
    return Rect{.x = rect.x(), .y = rect.y(), .width = rect.width(), .height = rect.height()};
}

// The pointer is only known while it is over an X11 window; GNOME on Wayland
// does not report it otherwise, and then the largest block gets the full chip.
std::optional<Point> pointerPosition() {
    const QPoint position = QCursor::pos();
    if (position.isNull()) {
        return std::nullopt;
    }
    return Point{.x = position.x(), .y = position.y()};
}

std::size_t largestBlock(std::span<const TranslatedBlock> blocks) {
    const auto largest = std::ranges::max_element(
        blocks, {}, [](const TranslatedBlock& block) { return block.block.bounds.area(); });
    return static_cast<std::size_t>(std::distance(blocks.begin(), largest));
}

}  // namespace

void OverlayImpl::show(std::span<const TranslatedBlock> blocks) {
    QMetaObject::invokeMethod(
        this, [this, shown = blocksWithChips(blocks)] { showOnGuiThread(shown); },
        Qt::QueuedConnection);
}

void OverlayImpl::clear() {
    QMetaObject::invokeMethod(this, [this] { showOnGuiThread({}); }, Qt::QueuedConnection);
}

std::vector<Rect> OverlayImpl::occupiedAreas() const {
    const std::scoped_lock lock{areasMutex_};
    return occupiedAreas_;
}

void OverlayImpl::showOnGuiThread(const std::vector<TranslatedBlock>& blocks) {
    removeChipsNotIn(blocks);
    addMissingChips(blocks);
    markNearestAsFull();
    rememberOccupiedAreas();
}

void OverlayImpl::removeChipsNotIn(const std::vector<TranslatedBlock>& blocks) {
    std::erase_if(chips_, [&blocks](const std::unique_ptr<ChipWindow>& chip) {
        return std::ranges::none_of(
            blocks, [&chip](const TranslatedBlock& block) { return showsBlock(*chip, block); });
    });
}

void OverlayImpl::addMissingChips(const std::vector<TranslatedBlock>& blocks) {
    for (const auto& block : blocks) {
        const bool shown = std::ranges::any_of(
            chips_,
            [&block](const std::unique_ptr<ChipWindow>& chip) { return showsBlock(*chip, block); });
        if (!shown) {
            chips_.push_back(std::make_unique<ChipWindow>(QString::fromStdString(block.translation),
                                                          block.block.bounds, ChipStyle::Marker));
            chips_.back()->show();
        }
    }
}

void OverlayImpl::markNearestAsFull() {
    if (chips_.empty()) {
        return;
    }
    std::vector<TranslatedBlock> shownBlocks;
    shownBlocks.reserve(chips_.size());
    for (const auto& chip : chips_) {
        shownBlocks.push_back(TranslatedBlock{
            .block = {.text = {}, .bounds = chip->textBlock(), .confidence = 0.0F}});
    }
    const auto nearest =
        nearestBlock(shownBlocks, pointerPosition()).value_or(largestBlock(shownBlocks));
    for (std::size_t index = 0; index < chips_.size(); ++index) {
        chips_[index]->setStyle(index == nearest ? ChipStyle::Full : ChipStyle::Marker);
    }
}

void OverlayImpl::rememberOccupiedAreas() {
    std::vector<Rect> areas;
    areas.reserve(chips_.size());
    for (const auto& chip : chips_) {
        areas.push_back(toRect(chip->geometry()));
    }
    const std::scoped_lock lock{areasMutex_};
    occupiedAreas_ = std::move(areas);
}

}  // namespace screenlingo::ui
