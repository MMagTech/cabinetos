// The animation primitive: easeOut, easeInOut and design::Animated, which
// every focus, fade and slide on the console runs on. Its default duration is
// design.h's kFocusDuration. Moved out of design.h in the restructure (#398).

#pragma once

#include <algorithm>
#include <cmath>

#include "design.h"

namespace design {

// --- Motion -----------------------------------------------------------------

// Ease-out is the default: things arrive quickly and settle. Ease-in-out is for
// a change of state the person asked for. Ease-in is used nowhere.
inline float easeOut(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

inline float easeInOut(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t < 0.5f ? 4.0f * t * t * t
                    : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

// One animated scalar that behaves the way the reference implementation's
// animations do: a change re-targets from wherever the value currently is, so
// an interruption mid-flight is smooth rather than a jump.
struct Animated {
    float from = 0, to = 0, elapsed = 0, duration = kFocusDuration;
    // The overlay sets this for the design system's ease-IN-out: a panel that
    // covers the game should leave as deliberately as it arrives, and an
    // ease-out exit snaps away at the end.
    bool smooth = false;

    void retarget(float target, float seconds) {
        if (target == to) return;
        from = value();
        to = target;
        duration = seconds;
        elapsed = 0;
    }
    void tick(float dt) { elapsed = std::min(elapsed + dt, duration); }
    // Jumps straight to the target. A screenshot should show the resting
    // focused state, not a frame part-way through the transition into it.
    void settle(float target) {
        retarget(target, kFocusDuration);
        elapsed = duration;
    }
    float value() const {
        if (duration <= 0) return to;
        const float t = elapsed / duration;
        return from + (to - from) * (smooth ? easeInOut(t) : easeOut(t));
    }
};

// A BOX IN THE MIDDLE OF THE SCREEN COMING AND GOING, with the dim it puts
// over what is behind it: the question panel's and the PIN pad's (choice.h,
// pin.h). The dim is apart from the box so that one box can follow another
// with the dim staying as it is; without that the screen behind flashes
// bright between the two (#862).
struct BoxFade {
    static constexpr float kIn = 0.280f;        // Settings' own arrival
    static constexpr float kOut = kIn;
    static constexpr float kMakeWay = 0.140f;   // out, with another box waiting
    Animated appear, dim;

    void open() {
        leaving_ = false;
        wait_ = 0.0f;
        appear = Animated{};
        appear.retarget(1.0f, kIn);
        dim = appear;
    }
    // Opened in another's place: the dim starts as that one left it, and
    // while it is still `going` this one waits, so two sets of words are
    // never on screen at once.
    void follow(float dimWas, bool going) {
        dim.settle(dimWas);
        dim.retarget(1.0f, kIn);
        wait_ = going ? kMakeWay : 0.0f;
    }
    void close(float seconds = kOut) {
        leaving_ = true;
        appear.smooth = dim.smooth = true;
        appear.retarget(0.0f, seconds);
        dim.retarget(0.0f, seconds);
    }
    // Another box takes its place: gone sooner, and the dim is that one's.
    void makeWay() {
        appear.settle(appear.value());
        close(kMakeWay);
        dim.settle(0.0f);
    }
    void forget() {
        leaving_ = false;
        appear.settle(0.0f);
        dim.settle(0.0f);
    }
    // The resting frame, for a capture.
    void settle() {
        leaving_ = false;
        wait_ = 0.0f;
        appear.settle(1.0f);
        dim.settle(1.0f);
    }
    bool leaving() const { return leaving_ && (appear.value() > 0.001f || dim.value() > 0.001f); }
    void tick(float dt) {
        if (wait_ > 0.0f) wait_ -= dt;
        else appear.tick(dt);
        dim.tick(dt);
    }

private:
    bool leaving_ = false;
    float wait_ = 0.0f;
};

// THE ITEM FOCUS JUST LEFT, fading out while the new one fades in. A list's
// focus animation starts again from nothing at every move, so drawing only
// the focused item with it dropped the one you left in a single frame.
// track() runs once a tick with the item focus is on now (-1 for none, as
// when focus has gone to another part of the screen); of(i) is how much
// focus look item i still has from being left, over `seconds`, the list's
// own focus duration. reset() is for a list that opens afresh, so nothing
// from its last showing fades.
struct LeftFocus {
    void track(int now, float dt, float seconds = kFocusDuration) {
        if (now != last_ && last_ >= 0) {
            left_ = last_;
            fade_.settle(1.0f);
            fade_.retarget(0.0f, seconds);
        }
        last_ = now;
        fade_.tick(dt);
    }
    float of(int i) const { return i == left_ && i != last_ ? fade_.value() : 0.0f; }
    void reset(int now) {
        last_ = now;
        left_ = -1;
    }

private:
    int left_ = -1, last_ = -1;
    Animated fade_;
};

}  // namespace design
