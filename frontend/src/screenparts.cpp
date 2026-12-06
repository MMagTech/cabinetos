#include "screenparts.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>

#include "covertiles.h"
#include "look.h"
#include "text.h"
#include "ui.h"

// "PRESS (A) TO ...", centred, with the A drawn as a button badge the way
// consoles prompt: a white disc with a dark A, on the text's x-height. Home's
// empty state says "Press (A) to open the Library" this way, and a game held
// after a state loads says "Press (A) to continue".
void drawPressPrompt(ui::Renderer& r, ui::TextRenderer& text, float sc,
                     const char* before, const char* after, float base,
                     float alpha, const char* button) {
    const ui::TextStyle st = ui::TextStyle::Title3;
    const float gap = 16.0f;
    const float badge = text.lineHeight(st, sc) * 0.95f;
    const float w1 = text.measure(before, st, sc);
    const float w2 = text.measure(after, st, sc);
    float x = (ui::kCanvasWidth - (w1 + gap + badge + gap + w2)) * 0.5f;
    text.draw(r, before, x, base, st, ui::Color::white(0.92f * alpha), sc);
    x += w1 + gap;
    const float capMid = base - text.ascent(st, sc) * 0.36f;
    r.draw(ui::Rect{x, capMid - badge * 0.5f, badge, badge, badge * 0.5f,
                    ui::Color::white(0.95f * alpha)});
    const float aw = text.measure(button, st, sc);
    text.draw(r, button, x + (badge - aw) * 0.5f, capMid + text.ascent(st, sc) * 0.36f, st,
              ui::Color{0.07f, 0.05f, 0.12f, alpha}, sc);
    x += badge + gap;
    text.draw(r, after, x, base, st, ui::Color::white(0.92f * alpha), sc);
}

namespace screens {

using design::Card;

// A capsule of words on the margin: the Library's Platforms and Collections, and
// LinkUp's Status. Its text starts on the margin and its focus sits outside that.
float pillWidth(ui::TextRenderer& text, const std::string& label, float sc) {
    return text.measure(label, ui::TextStyle::Title3, sc) + design::kPillPadX * 2.0f;
}

float pillHeight(ui::TextRenderer& text, float sc) {
    return text.lineHeight(ui::TextStyle::Title3, sc) + design::kPillPadY * 2.0f;
}

// THE SWITCHER IS TEXT, AND THE CAPSULE ONLY APPEARS UNDER FOCUS — 2026-09-21.
//
// It used to be a filled capsule at rest, which made the Library's first row a
// pair of controls where Home's first row is a pair of headings. MMagTech:
// *"the library and collection text dont seem to match home now either."*
// Home's "Recent" and "Favorites" are Title 3 on the backdrop with nothing
// behind them; these are the same words doing the same job and they are Title 3
// on the backdrop now too.
//
// It also settles the margin. A capsule cannot be aligned two ways at once —
// box-aligned puts its label 14 points inside everything else on the screen,
// text-aligned hangs the capsule 14 points outside the tiles below it — and
// text with no box behind it simply starts where the margin is, the way the
// heading on Home does.
//
// SELECTION IS STILL NOT FOCUS AND BOTH ARE STILL VISIBLE AT ONCE, which is the
// rule this has to keep: the SELECTED tab is full white and the other is dimmed
// to 45%, so which tab you are looking at survives focus walking away from it;
// FOCUS is the capsule, which appears only under the thing the cursor is on.
// The two signals are now different in kind rather than different in strength,
// which reads better from a sofa than two tints of the same white did.
void drawPill(Ctx& c, const std::string& label, float x, float y, bool selected,
              float f) {
    const float w0 = pillWidth(c.text, label, c.sc);
    const float h0 = pillHeight(c.text, c.sc);
    const float s = 1.0f + f * (design::kPillFocusScale - 1.0f);
    const float w = w0 * s, h = h0 * s;
    // `x` is the TEXT's left edge; the capsule is drawn a padding-width outside
    // it, so it grows around the label rather than pushing it along.
    const float px = x - design::kPillPadX - (w - w0) * 0.5f;
    const float py = y - (h - h0) * 0.5f;

    if (f > 0.001f)
        c.r.drawGlass(ui::Rect{px, py, w, h, h * 0.5f, ui::Color::white(0)},
                      design::kThinMaterialBlur,
                      ui::Color::white(look::sheen(f * design::kFocusedTint)));
    // The label does not move when the capsule grows: a focus scale that shoved
    // the words along would make the pair jitter as focus crossed them.
    c.text.draw(c.r, label, x,
                py + design::kPillPadY * s + c.text.ascent(ui::TextStyle::Title3, c.sc),
                ui::TextStyle::Title3,
                ui::Color::white(selected ? 1.0f : 0.45f), c.sc);
}

// Two caption lines with reserved space, so rows stay aligned whether a title
// wraps or not. One line truncated almost every real title at these widths —
// the reference implementation records that as a mistake already made.
//
// Greedy, and it breaks on spaces only. A CJK title has none, so it falls
// through to the truncating path below, which is the right answer for it: a
// Japanese title is short in characters and long in pixels.
std::vector<std::string> wrapTwoLines(ui::TextRenderer& text, const std::string& s,
                                      ui::TextStyle style, float sc, float width) {
    std::vector<std::string> lines;
    if (text.measure(s, style, sc) <= width) {
        lines.push_back(s);
        return lines;
    }

    // Break opportunities: after a space, and AFTER A HYPHEN. The hyphen is not
    // typographic pedantry — this library holds "TurboGrafx-16" and
    // "TurboGrafx-CD", which have no space between them and their only
    // distinguishing part, so a space-only wrap rendered both tiles as
    // "TurboGraf..." and made them the same tile to look at.
    //
    // A CJK title has neither, and falls through to the truncating path below,
    // which is the right answer for it: those are short in characters and long
    // in pixels.
    size_t brk = std::string::npos;
    std::string line;
    for (size_t i = 1; i <= s.size(); ++i) {
        const bool afterSpace = (i < s.size() && s[i] == ' ');
        const bool afterHyphen = (s[i - 1] == '-');
        if (!afterSpace && !afterHyphen) continue;
        const std::string candidate = s.substr(0, i);
        if (text.measure(candidate, style, sc) > width) break;
        // A space is dropped at the break; a hyphen stays on the line it ends.
        brk = afterSpace ? i + 1 : i;
        line = candidate;
    }
    if (brk == std::string::npos || brk >= s.size()) {
        // One unbreakable run. Truncate it rather than overflowing the column.
        lines.push_back(text.truncate(s, style, sc, width));
        return lines;
    }
    lines.push_back(line);
    lines.push_back(text.truncate(s.substr(brk), style, sc, width));
    return lines;
}

// The artwork focus treatment: lift, shadow, and a rim unless the element is a
// composite one. A rectangle drawn around a button whose label mixes art with
// its own text always crosses the text somewhere, which is why a platform tile
// and the hero card get the scale and the shadow and no rim.
void applyArtworkFocus(ui::Rect& rect, float f, bool rim) {
    rect.shadowBlur = f * design::kFocusShadowBlur;
    rect.shadowOffsetY = f * design::kFocusShadowOffsetY;
    rect.shadowColor = ui::Color::black(0.55f * f);
    if (rim) {
        rect.border = f * design::kFocusRimWidth;
        rect.borderColor = ui::palette::kFocusRim;
    }
}

// A TICK: a white disc with a check stamped on it, or, off, an empty ring;
// `size` its diameter, from its left edge `x`, centred on `cy`. Downloads'
// rows (36) and the light guns' calibration screen's finish.
void drawTick(Ctx& c, float x, float cy, float size, bool on, float a) {
    ui::Rect ring{x, cy - size * 0.5f, size, size, size * 0.5f,
                  ui::Color::white(on ? 0.95f * a : 0.0f)};
    if (!on) {
        ring.border = 3.0f;
        ring.borderColor = ui::Color::white(0.55f * a);
    }
    c.r.draw(ring);
    if (!on) return;
    // THE CHECK, stamped from small dots along its two strokes: the UI font has
    // no check mark, and a filled circle alone reads as a radio button. The
    // dots and their spacing grow with the disc, from 4.2 and 1.2 at 36.
    const float s = size, k = size / 36.0f;
    const float ax = x + s * 0.27f, ay = cy + s * 0.02f;
    const float bx = x + s * 0.43f, by = cy + s * 0.17f;
    const float ex = x + s * 0.74f, ey = cy - s * 0.17f;
    const float d = 4.2f * k;
    auto stroke = [&](float x0, float y0, float x1, float y1) {
        const float len = std::hypot(x1 - x0, y1 - y0);
        const int n = std::max(2, static_cast<int>(len / (1.2f * k)));
        for (int i = 0; i <= n; ++i) {
            const float t = static_cast<float>(i) / n;
            c.r.draw(ui::Rect{x0 + (x1 - x0) * t - d * 0.5f, y0 + (y1 - y0) * t - d * 0.5f, d, d,
                              d * 0.5f, ui::Color::black(0.85f * a)});
        }
    };
    stroke(ax, ay, bx, by);
    stroke(bx, by, ex, ey);
}

// A cover drawn into a box: the coloured panel that shows while the art decodes
// or if there is none, the art over it, and the rim on top — the rim is the
// focus indicator and nothing may sit above it.
// The kept mark, a tab in the top-right corner of a cover. See
// design::kKeptMark*. `f` is the cover's focus, 0 to 1.
//
// TOP-RIGHT AND NOT BOTTOM-RIGHT: box art puts its title at the top and its
// publisher logos and rating badges along the bottom, so the bottom corners are
// where a mark is most likely to land on something that matters. The top right
// is nearly always sky, or a border, or nothing.
void drawKeptMark(Ctx& c, const Card& card, float x, float y, float w, float radius, float f) {
    if (!card.kept) return;
    const float d = w * design::kKeptMarkShare + f * design::kFocusRimWidth;
    ui::Color fill = ui::palette::kScreenCyan;
    fill.a = design::kKeptMarkAlpha;
    ui::Rect tab{x + w - d, y, d, d, radius, fill};
    tab.shape = ui::Rect::Shape::Corner;
    tab.shadowBlur = design::kKeptMarkShadowBlur;
    tab.shadowColor = ui::Color::black(design::kKeptMarkShadowAlpha);
    c.r.draw(tab);
}

const ui::Image* coverUnder(ui::ImageCache& images, const ui::Image& now, const std::string& was) {
    if (was.empty() || (now.ready && now.fade >= 1.0f)) return nullptr;
    return images.held(was);
}

std::string coverInHand(ui::ImageCache& images, const std::string& cover, const std::string& was) {
    if (was.empty() || images.get(cover).ready || !images.held(was)) return cover;
    return was;
}

std::string roomCover(ui::ImageCache& images, const Card& card) {
    return card.coverLarge.empty() ? coverInHand(images, card.cover, card.coverWas)
                                   : coverInHand(images, card.coverLarge, card.coverLargeWas);
}

namespace {

CoverMode gMode = CoverMode::Sharp;
CoverLook gLook = CoverLook::Today;
bool gStandIn = true;
int gFewCovers = 0;
bool gMeterOn = false;
CoverMeter gMeter;

// A cover not in after this long is being fetched, not read from the drive:
// a stand-in under it then. Sooner, and a cover the drive gives in a frame or
// two would be drawn soft for those frames and then sharp.
constexpr float kStandInAfter = 0.10f;

// One tile's state on the screen, by its key, for the meter.
struct Track {
    Uint64 seen = 0;        // ms
    Uint64 blankSince = 0;  // ms, 0 when not blank
    Uint64 softSince = 0;   // ms, 0 when no stand-in shows
};
std::unordered_map<std::string, Track> gTracks;

void meter(const std::string& key, bool sharp, bool soft) {
    const Uint64 now = SDL_GetTicks();
    // Tiles scrolled away are forgotten, not counted: nobody saw them come in.
    static Uint64 swept = 0;
    if (now - swept > 1000) {
        swept = now;
        for (auto it = gTracks.begin(); it != gTracks.end();)
            it = now - it->second.seen > 500 ? gTracks.erase(it) : std::next(it);
    }
    Track& t = gTracks[key];
    t.seen = now;
    ++gMeter.tileFrames;
    if (!sharp && !soft) {
        ++gMeter.blankFrames;
        if (!t.blankSince) t.blankSince = now;
    } else if (t.blankSince) {
        ++gMeter.arrived;
        gMeter.longestBlank =
            std::max(gMeter.longestBlank, static_cast<float>(now - t.blankSince) / 1000.0f);
        t.blankSince = 0;
    }
    if (soft) {
        ++gMeter.softFrames;
        if (!t.softSince) t.softSince = now;
    } else if (t.softSince) {
        if (sharp) ++gMeter.swaps;
        gMeter.longestSoft =
            std::max(gMeter.longestSoft, static_cast<float>(now - t.softSince) / 1000.0f);
        t.softSince = 0;
    }
}

uint32_t titleHash(const std::string& title) {
    uint32_t h = 2166136261u;
    for (unsigned char ch : title) { h ^= ch; h *= 16777619u; }
    return h;
}

ui::Color mix(ui::Color a, ui::Color b, float t) {
    return ui::Color{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1.0f};
}

ui::Color darkHue(const Card& card) {
    return mix(design::colorForTitle(card.title, 0.40f, 0.34f), look::surface(), 0.35f);
}

// What a tile shows under its cover: before the cover is in, and with none.
ui::Color placeholder(const Card& card, bool none) {
    switch (gLook) {
        case CoverLook::Today: return card.art;
        case CoverLook::Quiet: return look::surface();
        case CoverLook::DarkHue: return darkHue(card);
        case CoverLook::MadeUp: return none ? darkHue(card) : look::surface();
    }
    return card.art;
}

// A made-up cover for a game with none: its name, and its system on a band
// across the foot. No stripes (MMagTech, 2026-12-06).
void drawMadeUp(Ctx& c, const Card& card, float x, float y, float w, float h, float radius) {
    const float k = w / design::kShelfCoverWidth;   // the shelf's size is 1
    // The band square along its top and rounded with the tile below: a
    // rounded box, and a square one over its top corners, in one opaque
    // colour so the two do not show where they overlap.
    const float band = h * 0.16f;
    const ui::Color bandColour = mix(darkHue(card), ui::Color{0, 0, 0, 1}, 0.30f);
    c.r.draw(ui::Rect{x, y + h - band, w, band, radius, bandColour});
    c.r.draw(ui::Rect{x, y + h - band, w, std::min(radius, band), 0.0f, bandColour});
    const float pad = 18.0f * k;
    const std::vector<std::string> lines =
        wrapTwoLines(c.text, card.title, ui::TextStyle::Title3, c.sc * k, w - pad * 2.0f);
    const float lh = c.text.lineHeight(ui::TextStyle::Title3, c.sc * k);
    float base = y + (h - band) * 0.5f - lh * static_cast<float>(lines.size()) * 0.5f +
                 c.text.ascent(ui::TextStyle::Title3, c.sc * k);
    for (const std::string& l : lines) {
        const float lw = c.text.measure(l, ui::TextStyle::Title3, c.sc * k);
        c.text.draw(c.r, l, x + (w - lw) * 0.5f, base, ui::TextStyle::Title3,
                    ui::Color::white(0.92f), c.sc * k);
        base += lh;
    }
    if (!card.platform.empty()) {
        const std::string sys = c.text.truncate(card.platform, ui::TextStyle::Caption1, c.sc * k,
                                                w - pad * 2.0f);
        const float sw = c.text.measure(sys, ui::TextStyle::Caption1, c.sc * k);
        const float ch = c.text.capHeight(ui::TextStyle::Caption1, c.sc * k);
        c.text.draw(c.r, sys, x + (w - sw) * 0.5f, y + h - band * 0.5f + ch * 0.5f,
                    ui::TextStyle::Caption1, ui::Color::white(0.70f), c.sc * k);
    }
}

// A tile's key, or empty for a game drawn as having no cover.
std::string tileKey(const Card& card) {
    if (gFewCovers > 0 && titleHash(card.title) % static_cast<uint32_t>(gFewCovers) != 0)
        return {};
    return covertiles::tileFor(card.cover, card.coverLarge);
}

}  // namespace

void setCoverMode(CoverMode m) { gMode = m; }
CoverMode coverMode() { return gMode; }
void setCoverLook(CoverLook l) { gLook = l; }
void setCoverStandIn(bool on) { gStandIn = on; }
void setFewCovers(int every) { gFewCovers = std::max(0, every); }
void setCoverMeter(bool on) { gMeterOn = on; }
CoverMeter takeCoverMeter() { return std::exchange(gMeter, CoverMeter{}); }

void wantCover(Ctx& c, const Card& card) {
    if (gMode != CoverMode::Sharp) return;
    const std::string key = tileKey(card);
    if (!key.empty()) c.images.get(key, ui::Want::Ahead);
}

void drawCover(Ctx& c, const Card& card, float x, float y, float w, float h,
               float radius, float f, bool rim, bool large) {
    // `large` asks for the 810x1080 original, and only the launch screen
    // does: it draws a 340x460 cover, 680 real pixels wide on a 4K panel.
    // Everything else draws the tile's cover, the large one shrunk to the most
    // a tile shows (covertiles.h), which is what the shelves, a grid and
    // Search drew RomM's 162x216 thumbnail for until 2026-12.
    const bool sharp = !large && gMode == CoverMode::Sharp;
    const bool big = (large || gMode == CoverMode::Big) && !card.coverLarge.empty();
    std::string key = sharp ? tileKey(card) : big ? card.coverLarge : card.cover;
    if (!sharp && !large && gFewCovers > 0 && tileKey(card).empty()) key.clear();
    const std::string was = sharp ? covertiles::tileFor(card.coverWas, card.coverLargeWas)
                            : big ? card.coverLargeWas
                                  : card.coverWas;
    // Drawn wholly off the screen (a shelf's and a grid's margin, so a cover
    // has started before it slides in) is ahead, not shown.
    const bool onScreen =
        x + w > 0.0f && x < ui::kCanvasWidth && y + h > 0.0f && y < ui::kCanvasHeight;
    const ui::Want want = !sharp ? ui::Want::Keep : onScreen ? ui::Want::Shown : ui::Want::Ahead;
    const ui::Image* img = key.empty() ? nullptr : &c.images.get(key, want);
    const bool none = !img || img->failed;

    // THE SMALL COVER STANDING IN, from the drive, while the sharp one is
    // fetched; asked for only once the sharp one has waited a moment, and
    // kept under it while it fades in.
    const ui::Image* stand = nullptr;
    if (sharp && gStandIn && img && !img->failed && !(img->ready && img->fade >= 1.0f)) {
        const std::string sk = covertiles::standInKey(card.cover);
        if (!sk.empty() && sk != key) {
            if (!img->ready && img->waited >= kStandInAfter) {
                const ui::Image& s = c.images.get(sk, want);
                if (s.ready) stand = &s;
            } else {
                stand = c.images.held(sk);
            }
        }
    }

    ui::Rect panel{x, y, w, h, radius, placeholder(card, none)};
    applyArtworkFocus(panel, f, rim);
    c.r.draw(panel);
    const bool madeUp = none && gLook == CoverLook::MadeUp;
    if (madeUp) drawMadeUp(c, card, x, y, w, h, radius);
    if (img) {
        if (const ui::Image* under = coverUnder(c.images, *img, was))
            ui::drawImage(c.r, *under, x, y, w, h, ui::Fit::Fill, 1.0f, radius);
        else if (stand)
            ui::drawImage(c.r, *stand, x, y, w, h, ui::Fit::Fill, 1.0f, radius);
        ui::drawImage(c.r, *img, x, y, w, h, ui::Fit::Fill, 1.0f, radius);
        if (gMeterOn && !large && onScreen && !img->failed)
            meter(key, img->ready, stand != nullptr && !(img->ready && img->fade >= 1.0f));
    }
    // Unfocused artwork sits back. See design::kRestArtDim.
    if ((img || madeUp) && f < 1.0f)
        c.r.draw(ui::Rect{x, y, w, h, radius,
                          ui::Color::black(look::restDim(design::kRestArtDim) * (1.0f - f))});
    // THE MARK AND THE GREY WITH OR WITHOUT ART. They came after a return
    // for a game with no cover, so a coverless greyed arcade set showed as
    // bright as a playable game and a coverless kept game had no dot
    // (#398, HOME-08).
    drawKeptMark(c, card, x, y, w, radius, f);
    // GREYED: a game this console cannot play until a controller is paired.
    // Held back whether focused or not, so focus lands on it and it still
    // reads as unavailable; its name says why.
    if (card.grey.value() > 0.0f || (!card.greySeen && !card.unavailable.empty()))
        c.r.draw(ui::Rect{x, y, w, h, radius,
                          ui::Color::black(design::kUnavailableDim *
                                           (card.greySeen ? card.grey.value() : 1.0f))});
    // Only over something drawn on the panel: the panel's own rim is the
    // same rim, and a second one on bare panel is a brighter edge.
    if (f > 0.0f && rim && (img || madeUp || !card.unavailable.empty())) {
        ui::Rect edge{x, y, w, h, radius, ui::Color::white(0)};
        edge.border = f * design::kFocusRimWidth;
        edge.borderColor = ui::palette::kFocusRim;
        c.r.draw(edge);
    }
}

// THE FOCUSED GAME'S LINE beside a heading: Home's shelves, a grid and Search
// each name the one card focus is on there, and they name it the same way.
// The name, then RomM's tags dimmer when `tags` (the caller's hasTwin, #383),
// then the system or the folder after a middle dot (`names`), then a greyed
// game's reason, dimmer. The system is at the name's brightness: it is part of the
// answer to "which game is this", where the tags and the reason are notes on
// it.
//
// A GREYED GAME SAYS WHY WHEREVER IT SHOWS. Home's shelves and Search leave
// such games out when they are built, but a card is shared: opening a grid
// asks again (gridOrder), so a Wii game on Recent greys there once a stream
// starts or the last Remote goes, and its line said nothing until this.
//
// A NOTE IN THE REASON'S PLACE for the controller a game needs and nobody has
// on (`on`, App::controllersOn): "Needs a controller" on a game that is not a
// Wii game while only Wii Remotes are on (a Remote starts only Wii games,
// App::refuseStartWithoutController), and "Needs a Wii Remote" on a Wii game that needs
// one while no Remote is on (it would start with nothing to play it, and a
// Remote turned on mid-game is not seen, #590). Never beside a reason of its
// own: a greyed game is not made playable by turning a controller on.
//
// THE LINE NAMES WHAT THE HEADING DOES NOT. The system, for a list that mixes
// systems under a heading that names none (Home's shelves, a collection,
// Search, #579). The folder, in the Arcade tile's grid, whose heading names
// the system and whose games come from every arcade folder (#611). Nothing
// in any other platform's own grid: its heading already says it.
//
// THE NAME IS WHAT GETS SHORTENED. Everything after it always shows, so a long
// title cannot push the system or the reason off the end of the line.
void drawFocusedLine(ui::Renderer& r, ui::TextRenderer& text, float sc, const Card& card,
                     bool tags, LineNames names, ControllersOn on, float x, float baseline,
                     float room, float nameAlpha) {
    const ui::TextStyle st = ui::TextStyle::Callout;
    const float gap = 24.0f;
    const std::string& what = names == LineNames::Folder ? card.folder : card.platform;
    const std::string sys = (names != LineNames::Nothing && !what.empty())
                                ? "   \xC2\xB7   " + what
                                : "";
    const bool showTags = tags && !card.tagLabel.empty();
    const std::string& reason = !card.unavailable.empty()                    ? card.unavailable
                                : (on.remote && !on.other && !card.wii) ? kNeedsController
                                : (!on.remote && card.needsRemote)      ? kNeedsRemote
                                                                        : card.unavailable;
    const bool showReason = !reason.empty();
    const float tagsW = showTags ? gap + text.measure(card.tagLabel, st, sc) : 0.0f;
    const float sysW = sys.empty() ? 0.0f : text.measure(sys, st, sc);
    const float reasonW = showReason ? gap + text.measure(reason, st, sc) : 0.0f;
    const std::string name =
        text.truncate(card.title, st, sc, std::max(0.0f, room - tagsW - sysW - reasonW));
    text.draw(r, name, x, baseline, st, ui::Color::white(nameAlpha), sc);
    x += text.measure(name, st, sc);
    if (showTags) {
        text.draw(r, card.tagLabel, x + gap, baseline, st, ui::Color::white(0.45f), sc);
        x += tagsW;
    }
    if (!sys.empty()) {
        text.draw(r, sys, x, baseline, st, ui::Color::white(nameAlpha), sc);
        x += sysW;
    }
    if (showReason)
        text.draw(r, reason, x + gap, baseline, st, ui::Color::white(0.45f), sc);
}

}  // namespace screens
