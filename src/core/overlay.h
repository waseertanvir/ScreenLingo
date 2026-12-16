#pragma once

#include <span>
#include <vector>

#include "core/block_translator.h"
#include "core/geometry.h"

namespace screenlingo {

// Shows translations on screen. Implementations must accept calls from any
// thread, since scans finish on a worker thread.
class Overlay {
public:
    Overlay() = default;
    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;
    Overlay(Overlay&&) = delete;
    Overlay& operator=(Overlay&&) = delete;
    virtual ~Overlay() = default;

    // Replaces what is shown with chips for the translated blocks.
    virtual void show(std::span<const TranslatedBlock> blocks) = 0;
    virtual void clear() = 0;

    // Screen areas the overlay currently covers. Scans ignore text there, so
    // the overlay never reads its own chips.
    [[nodiscard]] virtual std::vector<Rect> occupiedAreas() const = 0;
};

// Removes blocks that lie mostly inside any of the areas.
[[nodiscard]] std::vector<TextBlock> withoutBlocksInside(std::vector<TextBlock> blocks,
                                                         std::span<const Rect> areas);

}  // namespace screenlingo
