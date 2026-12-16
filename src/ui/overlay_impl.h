#pragma once

#include <QObject>

#include <memory>
#include <mutex>
#include <vector>

#include "core/overlay.h"
#include "ui/chip_window.h"

namespace screenlingo::ui {

// Qt overlay: one chip window per translated block. Calls from other
// threads are forwarded to the GUI thread.
class OverlayImpl final : public QObject, public Overlay {
public:
    OverlayImpl() = default;

    void show(std::span<const TranslatedBlock> blocks) override;
    void clear() override;
    [[nodiscard]] std::vector<Rect> occupiedAreas() const override;

private:
    void showOnGuiThread(const std::vector<TranslatedBlock>& blocks);
    void removeChipsNotIn(const std::vector<TranslatedBlock>& blocks);
    void addMissingChips(const std::vector<TranslatedBlock>& blocks);
    void markNearestAsFull();
    void rememberOccupiedAreas();

    std::vector<std::unique_ptr<ChipWindow>> chips_;

    mutable std::mutex areasMutex_;
    std::vector<Rect> occupiedAreas_;
};

}  // namespace screenlingo::ui
