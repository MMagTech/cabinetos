// The cover that drops as a card starts its game (nfccover.h).

#include "nfccover.h"

#include <algorithm>
#include <cmath>

#include "look.h"
#include "pin.h"
#include "screenparts.h"
#include "ui.h"

namespace {

// Layout and times, starting values to be judged on the television.
constexpr float kAspect = 4.0f / 3.0f;          // a cover's height over its width
constexpr float kRadius = 18.0f / 500.0f;       // of its width
constexpr float kGlide = 0.45f;
constexpr float kGroundIn = 0.30f;
constexpr float kFallAfter = 0.15f;             // the screen has begun to fade
constexpr float kFall = 0.32f;
constexpr float kSettle = 0.22f;                // the small give as it lands
constexpr float kGive = 16.0f;
constexpr float kArtWait = 0.8f;                // for its picture, at most
constexpr float kBarGap = 47.0f, kBarH = 9.0f;
constexpr float kPiece = 0.28f;                 // of the bar, the moving piece
constexpr float kPieceSeconds = 1.6f;

struct Stand { float x, y, w; };
Stand standAt(NfcCover::Place p) {
    switch (p) {
        case NfcCover::Place::Who: return {ui::kCanvasWidth * 0.5f, 264.0f, 280.0f};
        case NfcCover::Place::Beside: return {screens::PinScreen::kBesideX, 250.0f, 280.0f};
        case NfcCover::Place::Middle: break;
    }
    return {ui::kCanvasWidth * 0.5f, ui::kCanvasHeight * 0.5f, 500.0f};
}

}  // namespace

void NfcCover::drop(const design::Card& card, Place at) {
    // The same game's cover already there only goes where it is wanted.
    if (holding_ && card_.id == card.id) { to(at); return; }
    card_ = card;
    // The cover alone: no mark for a kept game, no grey.
    card_.kept = false;
    card_.unavailable.clear();
    card_.grey.settle(0.0f);
    at_ = at;
    holding_ = true;
    since_ = waited_ = 0.0f;
    fraction_ = shown_ = -1.0f;
    out_.settle(1.0f);
    bar_.settle(0.0f);
    ground_.smooth = true;
    if (!full()) ground_.settle(0.0f);
    ground_.retarget(at == Place::Middle ? 1.0f : 0.0f, kGroundIn);
    const Stand s = standAt(at);
    for (design::Animated* a : {&x_, &y_, &w_}) a->smooth = true;
    x_.settle(s.x);
    y_.settle(s.y);
    w_.settle(s.w);
}

void NfcCover::to(Place at) {
    if (!holding_ || at == at_) return;
    at_ = at;
    const Stand s = standAt(at);
    x_.retarget(s.x, kGlide);
    y_.retarget(s.y, kGlide);
    w_.retarget(s.w, kGlide);
    ground_.retarget(at == Place::Middle ? 1.0f : 0.0f, kGlide);
}

void NfcCover::release(float seconds) {
    if (!holding_) return;
    holding_ = false;
    out_.smooth = true;
    out_.retarget(0.0f, seconds);
}

void NfcCover::setBar(float fraction) {
    bar_.retarget(1.0f, 0.3f);
    fraction_ = fraction < 0.0f ? -1.0f : std::min(1.0f, fraction);
}

bool NfcCover::still() const {
    const auto there = [](const design::Animated& a) { return a.elapsed >= a.duration; };
    return holding_ && since_ >= kFallAfter + kFall + kSettle && there(x_) && there(y_) &&
           there(w_) && there(ground_);
}

void NfcCover::tick(float dt, ui::ImageCache& images) {
    if (!visible()) return;
    out_.tick(dt);
    ground_.tick(dt);
    bar_.tick(dt);
    x_.tick(dt);
    y_.tick(dt);
    w_.tick(dt);
    slide_ += dt;
    if (fraction_ < 0.0f) shown_ = -1.0f;
    else if (shown_ < 0.0f) shown_ = fraction_;
    else shown_ += (fraction_ - shown_) * std::min(1.0f, dt * 8.0f);
    // IT FALLS WITH ITS PICTURE ON IT, not as a bare tile that fills in after
    // it has landed, unless the picture is a long time coming.
    if (since_ < kFallAfter) {
        since_ = std::min(since_ + dt, kFallAfter);
        return;
    }
    const std::string& key = card_.coverLarge.empty() ? card_.cover : card_.coverLarge;
    if (since_ <= kFallAfter && !key.empty() && (waited_ += dt) < kArtWait) {
        const ui::Image& art = images.get(key, ui::Want::Keep);
        if (!art.ready && !art.failed) return;
    }
    since_ += dt;
}

void NfcCover::draw(screens::Ctx& c) {
    if (!visible()) return;
    const float a = out_.value();
    const float keep = c.r.contentAlpha();
    c.r.setContentAlpha(1.0f);
    drawGround(c, a * ground_.value());

    const float w = w_.value(), h = w * kAspect;
    const float x = x_.value() - w * 0.5f;
    float y = y_.value() - h * 0.5f;
    const float t = since_ - kFallAfter;
    if (t <= 0.0f) {
        c.r.setContentAlpha(keep);
        return;
    }
    if (t < kFall) {
        const float left = 1.0f - (t / kFall) * (t / kFall);   // falling: slow, then fast
        y -= (y + h + 40.0f) * left;
    } else if (t < kFall + kSettle) {
        y += kGive * (w / 500.0f) * std::sin((t - kFall) / kSettle * 3.14159265f);
    }
    c.r.setContentAlpha(a);
    screens::drawCover(c, card_, x, y, w, h, kRadius * w, 1.0f, 1.0f, /*rim=*/false,
                       /*large=*/true);
    if (bar_.value() > 0.001f) drawBar(c, x, y + h + kBarGap, w, bar_.value());
    c.r.setContentAlpha(keep);
}

// Home's own background with this game lit on it: the theme of whoever is
// playing, the cover over it out of focus, and the scrim (backdrop.cpp).
void NfcCover::drawGround(screens::Ctx& c, float a) {
    if (a <= 0.001f) return;
    c.r.drawBackdrop(look::backdrop(), a);
    screens::drawRoom(c.r, c.images, screens::roomCover(c.images, card_), a,
                      design::kHomeBackdropFill, design::kHomeBackdropTexels);
    c.r.draw(ui::Rect{0, 0, ui::kCanvasWidth, ui::kCanvasHeight, 0,
                      ui::Color::black(look::artScrim(design::kHomeBackdropScrim) * a)});
}

void NfcCover::drawBar(screens::Ctx& c, float x, float y, float w, float a) {
    c.r.draw(ui::Rect{x, y, w, kBarH, kBarH * 0.5f, ui::Color::white(0.18f * a)});
    ui::Color fill = ui::palette::kScreenCyan;
    fill.a *= a;
    if (shown_ >= 0.0f) {
        const float got = w * shown_;
        if (got >= kBarH) c.r.draw(ui::Rect{x, y, got, kBarH, kBarH * 0.5f, fill});
        return;
    }
    // From off one end to off the other, cut to the bar.
    const float at = std::fmod(slide_, kPieceSeconds) / kPieceSeconds;
    const float from = std::max(0.0f, w * ((1.0f + kPiece) * at - kPiece));
    const float to = std::min(w, w * (1.0f + kPiece) * at);
    if (to - from >= kBarH) c.r.draw(ui::Rect{x + from, y, to - from, kBarH, kBarH * 0.5f, fill});
}
