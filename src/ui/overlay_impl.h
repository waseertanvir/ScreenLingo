#pragma once

#include <QObject>
#include <QTimer>

#include <mutex>
#include <optional>
#include <vector>

#include "core/overlay.h"
#include "core/pointer_tracker.h"
#include "ui/chip_window.h"

namespace screenlingo::ui {

// Shows the translation of the block under the pointer, and nothing else.
// Translations for every block are ready from the latest scan, so the chip
// appears as soon as the pointer reaches a block. Calls from other threads
// are forwarded to the GUI thread.
class OverlayImpl final : public QObject, public Overlay {
public:
    explicit OverlayImpl(PointerTracker& pointer);

    void show(std::span<const TranslatedBlock> blocks) override;
    void clear() override;
    [[nodiscard]] std::vector<Rect> occupiedAreas() const override;

private:
    void replaceBlocks(std::vector<TranslatedBlock> blocks);
    void followPointer();
    [[nodiscard]] bool isOverShownChip(Point pointer) const;
    void showChipFor(const TranslatedBlock& block);
    void hideChip();
    void setOccupiedArea(std::optional<Rect> area);

    PointerTracker& pointer_;
    QTimer pointerTimer_;
    ChipWindow chip_;
    std::vector<TranslatedBlock> blocks_;

    mutable std::mutex areaMutex_;
    std::optional<Rect> occupiedArea_;
};

}  // namespace screenlingo::ui
