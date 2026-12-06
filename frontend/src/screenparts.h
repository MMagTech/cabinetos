// The parts more than one screen draws: the press prompt, and the caption,
// focus, kept-mark, tick, cover and focused-game-line helpers the screens' files and
// Home (home.cpp) share. Moved out of main.cpp and screens.cpp in the
// restructure (#398).
// choice.cpp keeps its own near-copy of the prompt (another button letter, no
// fade), as it was.

#pragma once

#include <string>
#include <vector>

#include "image.h"
#include "screens.h"

void drawPressPrompt(ui::Renderer& r, ui::TextRenderer& text, float sc, const char* before,
                     const char* after, float base, float alpha, const char* button = "A");

namespace screens {

float pillWidth(ui::TextRenderer& text, const std::string& label, float sc);
float pillHeight(ui::TextRenderer& text, float sc);
void drawPill(Ctx& c, const std::string& label, float x, float y, bool selected, float f);

// Defined in screenparts.cpp, each with what it does and why.
std::vector<std::string> wrapTwoLines(ui::TextRenderer& text, const std::string& s,
                                      ui::TextStyle style, float sc, float width);
void applyArtworkFocus(ui::Rect& rect, float f, bool rim);
void drawKeptMark(Ctx& c, const design::Card& card, float x, float y, float w, float radius,
                  float f);
void drawTick(Ctx& c, float x, float cy, float size, bool on, float a);
void drawCover(Ctx& c, const design::Card& card, float x, float y, float w, float h,
               float radius, float f, bool rim, bool large = false);
// A card's cover asked for before it is on the screen, where a scroll is
// heading (ui::Want::Ahead): loaded after what is shown, dropped if the
// scroll turns back.
void wantCover(Ctx& c, const design::Card& card);

// TRY-OUT, for judging on the television (--cover-look, --cover-stand-in,
// --few-covers): what a tile shows before its cover is in, or with none.
enum class CoverLook {
    Today,     // the title's own bright colour (colorForTitle at 45%, 62%)
    Quiet,     // one quiet tone, the menus' own surface (look::surface)
    DarkHue,   // the title's colour, dark and greyed, toward that surface
    MadeUp,    // Quiet while loading; with no cover, DarkHue with its name
};
void setCoverLook(CoverLook l);
// Whether the small cover stands in, from the drive, while the sharp one
// is fetched (covertiles.h).
void setCoverStandIn(bool on);
// TRY-OUT, for measuring old against new on the A9 (--covers before|big):
// Before draws the small cover in first-come order as until 2026-12, Big the
// large one as it is (what --big-covers showed), Sharp this change.
enum class CoverMode { Sharp, Before, Big };
void setCoverMode(CoverMode m);
CoverMode coverMode();
// Every game but one in `every` drawn as if it had no cover: a library as a
// new player's may be. 0 is off.
void setFewCovers(int every);

// MEASURED ONLY WITH --cover-meter: what the covers on the screen did since
// the last take. A cover that came in while its tile was on the screen, and
// the longest any tile was blank first; a small cover that stood in and was
// then replaced while on the screen (a visible soft-to-sharp change), and the
// longest one stood in.
struct CoverMeter {
    int arrived = 0;
    float longestBlank = 0.0f;
    int swaps = 0;
    float longestSoft = 0.0f;
    int tileFrames = 0, blankFrames = 0, softFrames = 0;
};
void setCoverMeter(bool on);
CoverMeter takeCoverMeter();
// A COVER THAT RomM CHANGED with the console on keeps its old picture until the
// new one is in (#730): `was`, when it is still in hand. The picture to draw
// under one not fully in yet, or nothing; which of the two to light the room
// with; and that for a card, by its large cover.
const ui::Image* coverUnder(ui::ImageCache& images, const ui::Image& now, const std::string& was);
std::string coverInHand(ui::ImageCache& images, const std::string& cover, const std::string& was);
std::string roomCover(ui::ImageCache& images, const design::Card& card);
void drawFocusedLine(ui::Renderer& r, ui::TextRenderer& text, float sc, const design::Card& card,
                     bool tags, LineNames names, ControllersOn on, float x, float baseline,
                     float room, float nameAlpha);

}  // namespace screens
