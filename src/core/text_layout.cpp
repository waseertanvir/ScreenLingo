#include "core/text_layout.h"

#include <algorithm>
#include <iterator>
#include <ranges>

namespace screenlingo {

namespace {

// Word gaps are about a third of a line height; column gutters are wider.
constexpr double MAX_WORD_GAP_IN_LINE_HEIGHTS = 1.0;
// Typical line spacing is 0.2-0.5 line heights; paragraph and widget gaps are larger.
constexpr double MAX_LINE_GAP_IN_LINE_HEIGHTS = 0.8;
// Headings next to body text usually differ by more than this.
constexpr double MAX_HEIGHT_RATIO = 1.5;

int smallerHeight(const Rect& first, const Rect& second) {
    return std::min(first.height, second.height);
}

int largerHeight(const Rect& first, const Rect& second) {
    return std::max(first.height, second.height);
}

bool overlapHorizontally(const Rect& first, const Rect& second) {
    return first.x < second.right() && second.x < first.right();
}

bool shareARow(const Rect& first, const Rect& second) {
    const int overlap = std::min(first.bottom(), second.bottom()) - std::max(first.y, second.y);
    return 2 * overlap >= smallerHeight(first, second);
}

bool isWithinWordGap(const Rect& left, const Rect& right) {
    const int gap = right.x - left.right();
    const int height = largerHeight(left, right);
    return gap >= -height / 2 && gap <= MAX_WORD_GAP_IN_LINE_HEIGHTS * height;
}

bool isCloseBelow(const Rect& upper, const Rect& lower) {
    const int gap = lower.y - upper.bottom();
    const int height = smallerHeight(upper, lower);
    return gap >= -height / 2 && gap <= MAX_LINE_GAP_IN_LINE_HEIGHTS * height;
}

bool haveSimilarHeight(const Rect& first, const Rect& second) {
    const int smaller = smallerHeight(first, second);
    return smaller > 0 && largerHeight(first, second) <= MAX_HEIGHT_RATIO * smaller;
}

bool continuesLine(const TextLine& line, const TextLine& fragment) {
    return shareARow(line.bounds, fragment.bounds) && isWithinWordGap(line.bounds, fragment.bounds);
}

bool continuesBlock(const TextLine& lastLine, const TextLine& line) {
    return overlapHorizontally(lastLine.bounds, line.bounds) &&
           isCloseBelow(lastLine.bounds, line.bounds) &&
           haveSimilarHeight(lastLine.bounds, line.bounds);
}

// Searches newest first, because the match is almost always the latest entry.
template <typename Item, typename Predicate>
Item* findLatest(std::vector<Item>& items, Predicate matches) {
    auto newestFirst = std::views::reverse(items);
    const auto found = std::ranges::find_if(newestFirst, matches);
    return found == newestFirst.end() ? nullptr : &*found;
}

void append(TextLine& line, const TextLine& fragment) {
    line.text += ' ' + fragment.text;
    line.bounds = boundingUnion(line.bounds, fragment.bounds);
    line.confidence = (line.confidence + fragment.confidence) / 2.0F;
}

std::vector<TextLine> sortedLeftToRight(std::span<const TextLine> fragments) {
    std::vector<TextLine> sorted{fragments.begin(), fragments.end()};
    std::ranges::stable_sort(sorted, std::less{},
                             [](const TextLine& line) { return line.bounds.x; });
    return sorted;
}

void sortTopToBottom(std::vector<TextLine>& lines) {
    std::ranges::stable_sort(lines, std::less{},
                             [](const TextLine& line) { return line.bounds.y; });
}

using LineGroup = std::vector<TextLine>;

TextBlock toBlock(const LineGroup& group) {
    TextBlock block{.text = group.front().text,
                    .bounds = group.front().bounds,
                    .confidence = group.front().confidence};
    for (const auto& line : std::span{group}.subspan(1)) {
        block.text += '\n' + line.text;
        block.bounds = boundingUnion(block.bounds, line.bounds);
        block.confidence += line.confidence;
    }
    block.confidence /= static_cast<float>(group.size());
    return block;
}

}  // namespace

std::vector<TextBlock> assembleBlocks(std::span<const TextLine> fragments) {
    return groupLinesIntoBlocks(joinLineFragments(fragments));
}

std::vector<TextLine> joinLineFragments(std::span<const TextLine> fragments) {
    std::vector<TextLine> lines;
    for (const auto& fragment : sortedLeftToRight(fragments)) {
        auto* line = findLatest(
            lines, [&](const TextLine& candidate) { return continuesLine(candidate, fragment); });
        if (line != nullptr) {
            append(*line, fragment);
        } else {
            lines.push_back(fragment);
        }
    }
    sortTopToBottom(lines);
    return lines;
}

std::vector<TextBlock> groupLinesIntoBlocks(std::span<const TextLine> lines) {
    std::vector<LineGroup> groups;
    for (const auto& line : lines) {
        auto* group = findLatest(groups, [&](const LineGroup& candidate) {
            return continuesBlock(candidate.back(), line);
        });
        if (group != nullptr) {
            group->push_back(line);
        } else {
            groups.push_back({line});
        }
    }
    std::vector<TextBlock> blocks;
    blocks.reserve(groups.size());
    std::ranges::transform(groups, std::back_inserter(blocks), toBlock);
    return blocks;
}

}  // namespace screenlingo
