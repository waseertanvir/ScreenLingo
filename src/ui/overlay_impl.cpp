#include "ui/overlay_impl.h"

#include <QMetaObject>

#include "core/chip_layout.h"

namespace screenlingo::ui {

namespace {

// Fast enough to feel immediate, slow enough to cost next to nothing. The
// timer only runs while there are translations to show.
constexpr std::chrono::milliseconds POINTER_INTERVAL{100};

Rect toRect(const QRect& rect) {
    return Rect{.x = rect.x(), .y = rect.y(), .width = rect.width(), .height = rect.height()};
}

}  // namespace

OverlayImpl::OverlayImpl(PointerTracker& pointer) : pointer_(pointer) {
    pointerTimer_.setInterval(POINTER_INTERVAL);
    connect(&pointerTimer_, &QTimer::timeout, this, [this] { followPointer(); });
}

void OverlayImpl::show(std::span<const TranslatedBlock> blocks) {
    QMetaObject::invokeMethod(
        this, [this, translated = blocksWithChips(blocks)] { replaceBlocks(translated); },
        Qt::QueuedConnection);
}

void OverlayImpl::clear() {
    QMetaObject::invokeMethod(this, [this] { replaceBlocks({}); }, Qt::QueuedConnection);
}

std::vector<Rect> OverlayImpl::occupiedAreas() const {
    const std::scoped_lock lock{areaMutex_};
    return occupiedArea_ ? std::vector{*occupiedArea_} : std::vector<Rect>{};
}

void OverlayImpl::replaceBlocks(std::vector<TranslatedBlock> blocks) {
    blocks_ = std::move(blocks);
    if (blocks_.empty()) {
        pointerTimer_.stop();
        hideChip();
        return;
    }
    pointerTimer_.start();
    followPointer();
}

void OverlayImpl::followPointer() {
    const auto pointer = pointer_.pointer();
    if (!pointer) {
        hideChip();
        return;
    }
    if (const auto hovered = blockUnder(blocks_, *pointer)) {
        showChipFor(blocks_[*hovered]);
    } else if (!isOverShownChip(*pointer)) {
        hideChip();
    }
}

// Moving from the text onto its chip, e.g. to read a long translation, keeps
// the chip open.
bool OverlayImpl::isOverShownChip(Point pointer) const {
    return chip_.isVisible() && toRect(chip_.geometry()).contains(pointer);
}

void OverlayImpl::showChipFor(const TranslatedBlock& block) {
    if (chip_.isVisible() && chip_.textBlock() == block.block.bounds) {
        return;
    }
    chip_.showTranslation(QString::fromStdString(block.translation), block.block.bounds);
    setOccupiedArea(toRect(chip_.geometry()));
}

void OverlayImpl::hideChip() {
    if (chip_.isVisible()) {
        chip_.hide();
        setOccupiedArea(std::nullopt);
    }
}

void OverlayImpl::setOccupiedArea(std::optional<Rect> area) {
    const std::scoped_lock lock{areaMutex_};
    occupiedArea_ = area;
}

}  // namespace screenlingo::ui
