// Where the covers of one row are: Home's shelves and Search's results. Every
// cover is as tall as the row, and all are one width but a Steam game's, whose
// own shape is narrower (#908, Card::shape): it takes its own width and no
// more, so the gaps stay even. A row with none of those is exactly where it
// was when every cover had the same width.

#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "card.h"

namespace rowplaces {

// How much of the usual width a card's cover leaves over.
inline float spare(const design::Card& c, float width) {
    return width * (1.0f - c.shape / design::kCoverShape);
}

class Places {
public:
    Places(const std::vector<design::Card>& cards, const std::vector<int>& row, float width, float gap)
        : width_(width), pitch_(width + gap) {
        before_.reserve(row.size() + 1);
        before_.push_back(0.0f);
        for (const int i : row)
            before_.push_back(before_.back() + (i >= 0 && static_cast<size_t>(i) < cards.size()
                                                    ? spare(cards[static_cast<size_t>(i)], width)
                                                    : 0.0f));
    }
    // A cover's left edge, from the row's own; and, for the slot past the
    // last, where one more would be.
    float x(size_t slot) const { return static_cast<float>(slot) * pitch_ - left(slot); }
    // How much the covers before it left over.
    float left(size_t slot) const { return before_[std::min(slot, before_.size() - 1)]; }
    float width(size_t slot) const { return width_ - (left(slot + 1) - left(slot)); }
    // The cover whose middle is nearest a point on the row, the later of two.
    size_t nearest(float at) const {
        size_t best = 0;
        for (size_t s = 1; s + 1 < before_.size(); ++s)
            if (std::fabs(middle(s) - at) <= std::fabs(middle(best) - at)) best = s;
        return best;
    }
    float middle(size_t slot) const { return x(slot) + width(slot) * 0.5f; }

private:
    float width_, pitch_;
    std::vector<float> before_;   // for each slot, and one more
};

}  // namespace rowplaces
