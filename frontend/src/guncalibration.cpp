// The light guns' calibration screen (#575 rules 12 and 13): over everything,
// a game paused under it, opened by Settings' Light gun calibration row or by
// a gun's D-pad held left three seconds, in the menus or in any game.
//
// WHAT IT SHOWS, the whole time it is open: the border around a black screen,
// a target at its middle, and a crosshair for each gun plugged in, in that
// gun's own colour, where the gun points; and the words "Aim at the target
// with the gun's sights. If the crosshair isn't on the target, hold the D-pad
// left for 3 seconds, then aim at the target and pull the trigger." This is
// the console's own setup screen, so it shows crosshairs, which games never
// do (#575: the gun aims for real); and it says how to re-aim a gun, which
// nothing else on the console does (rule 13: in a game the hold works with
// nothing on screen about it). docs/decisions/2026-11-28-light-gun-calibration-screen.md.
//
// THE CAMERA IS SET QUIETLY. Each gun's camera is swept (guncamera.h) once
// the gun has been aimed at the screen for a second, or three seconds after
// it could be, whichever is first, with one small line, "Setting the camera
// for this room". Then "Pull the trigger to finish" (Press (A) to finish to a
// pad). A gun whose camera saw the border at no exposure keeps what it had;
// when no gun's did, "Couldn't see the screen" and "Pull the trigger to try
// again".
//
// SINDEN'S OWN CALIBRATION: after the D-pad is held left, Sinden's software
// holds the gun's aim at exactly the middle (lightgun::parked) until the
// trigger sets its calibration, kept in the gun, or the pump cancels it. Its
// crosshair then sits at the middle, the words are the same, and nothing else
// shows: the camera is not judged meanwhile, since the reading says nothing
// of it, and the trigger then is Sinden's, never the screen's finish. While
// Sinden holds a gun's aim only that gun can leave the screen, or Sinden
// would set its calibration at the gun's next shot wherever it pointed.
//
// EITHER ANSWER WORKS on whether Sinden's software sees the D-pad held left
// while the console holds the gun's input devices: the console opens the
// screen from the hold it reads itself. The log says which, within a second
// and a half of the hold: "held at the middle by Sinden" or "not held at the
// middle". And if the gun reports no trigger while Sinden calibrates, "moves
// again with no shot seen" says so.

#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "guncamera.h"
#include "lightgun.h"
#include "screenparts.h"
#include "sound.h"

using namespace design;   // NOLINT: the design system's names (design.h, motion.h, card.h)

namespace {

static_assert(lightgun::kMaxGuns == 2, "App::GunCalibration holds two guns");

// A gun aimed at the screen this long, its reading on it all the while, has
// its camera swept; one never aimed is swept this long after it could be.
constexpr int64_t kAimedMs = 1000;
constexpr int64_t kSweepAnywayMs = 3000;
// The shot that sets Sinden's calibration can come in the same report as the
// aim it lets go of: a shot this soon after the aim left the middle is still
// Sinden's.
constexpr int64_t kShotLetGoMs = 500;
// How long after the hold the log waits for Sinden's software to hold the
// aim at the middle before it says Sinden is not calibrating: its own three
// seconds start from the same press as the console's.
constexpr int64_t kSindenHoldsMs = 1500;

// Each gun's own colour: gun 1 the console's cyan, gun 2 its amber.
const ui::Color kGunColour[2] = {ui::palette::kScreenCyan, ui::palette::kMarqueeAmber};

constexpr const char* kAim = "Aim at the target with the gun's sights.";
constexpr const char* kHold1 = "If the crosshair isn't on the target, hold the D-pad left for 3 seconds,";
constexpr const char* kHold2 = "then aim at the target and pull the trigger.";

}  // namespace

void App::openGunCalibration(int gun) {
    using Camera = GunCalibration::Camera;
    const int64_t t = lightgun::clockMs();
    const bool was = gunCal.open();
    if (!was) {
        for (GunCalibration::Gun& g : gunCal.guns) g = GunCalibration::Gun{Camera::Waiting, t};
        gunCal.view = {};
        gunCal.isOpen = true;
        gunCal.gunInUse = gun >= 0 || lastPressFromGun;
        // A direction held in the menus as the D-pad was held left stops
        // repeating behind the screen; every press is the screen's now.
        letGoOfHeld();
        gunCal.shown.retarget(1.0f, kFocusDuration);
        sound::play(sound::Cue::Activate);
    }
    if (gun >= 0 && gun < lightgun::kMaxGuns) {
        // A HOLD: this gun's camera waits until Sinden's software lets go of
        // its aim, if it holds it.
        GunCalibration::Gun& g = gunCal.guns[gun];
        if (g.camera == Camera::Setting) guncamera::cancel(gun);
        g = GunCalibration::Gun{Camera::Waiting, t, t};
        gunCal.gunInUse = true;
    }
    std::fprintf(stderr, "[guncal] open%s%s%s\n", was ? " again" : "",
                 gun < 0 ? " from Settings" : (gun == 0 ? " by gun 1's hold" : " by gun 2's hold"),
                 playing ? ", the game paused" : "");
}

void App::closeGunCalibration(const char* why) {
    if (!gunCal.open()) return;
    for (int n = 0; n < lightgun::kMaxGuns; ++n)
        if (gunCal.guns[n].camera == GunCalibration::Camera::Setting) guncamera::cancel(n);
    std::fprintf(stderr, "[guncal] closed: %s\n", why);
    gunCal.isOpen = false;
    gunCal.shown.settle(0.0f);
    gunCal.capture = false;
}

void App::followGunCalibration(float dt) {
    using Camera = GunCalibration::Camera;
    using View = GunCalibration::View;
    gunCal.shown.tick(dt);
    if (!gunCal.open() || gunCal.capture) return;
    const unsigned plugged = lightgun::plugged();
    if (plugged == 0) {
        closeGunCalibration("no gun is plugged in");
        return;
    }
    const int64_t t = lightgun::clockMs();
    View v;
    bool waiting = false, setting = false, set = false, unseen = false, held = false;
    for (int n = 0; n < lightgun::kMaxGuns; ++n) {
        GunCalibration::Gun& g = gunCal.guns[n];
        if (!(plugged & (1u << n))) {
            if (g.camera == Camera::Setting) guncamera::cancel(n);
            g = GunCalibration::Gun{Camera::Waiting, t};
            continue;
        }
        const bool parked = lightgun::parked(n);
        held = held || parked;
        // WHAT SINDEN'S SOFTWARE DID WITH THE HOLD, for the log.
        if (parked && !g.sawHeld) {
            g.sawHeld = g.saidHeld = true;
            std::fprintf(stderr, "[guncal] gun %d's aim is held at the middle by Sinden: it is "
                                 "calibrating\n",
                         n + 1);
        } else if (!parked && !g.saidHeld && g.heldAt >= 0 && t - g.heldAt >= kSindenHoldsMs) {
            g.saidHeld = true;
            std::fprintf(stderr, "[guncal] gun %d's aim not held at the middle %lld ms after the "
                                 "hold: Sinden is not calibrating\n",
                         n + 1, static_cast<long long>(kSindenHoldsMs));
        } else if (!parked && g.sawHeld) {
            g.sawHeld = false;
            std::fprintf(stderr, "[guncal] gun %d's aim moves again: Sinden set or cancelled its "
                                 "calibration\n",
                         n + 1);
        }
        // THE CAMERA. Not judged while Sinden holds the aim: the reading
        // says nothing of it then.
        if (parked) {
            if (g.camera == Camera::Setting) {
                guncamera::cancel(n);
                g.camera = Camera::Waiting;
            }
            if (g.camera == Camera::Waiting) g.waitingSince = t;
        } else if (g.camera == Camera::Waiting) {
            const lightgun::Sight s = lightgun::sight(n, t - kAimedMs);
            const bool aimed = s.offMs == 0 && s.onMs >= kAimedMs - 100;
            if (aimed || t - g.waitingSince >= kSweepAnywayMs) {
                std::fprintf(stderr, "[guncal] gun %d %s: setting its camera\n", n + 1,
                             aimed ? "aimed at the screen" : "not aimed yet");
                g.camera = Camera::Setting;
                guncamera::calibrate(n);
            }
        } else if (g.camera == Camera::Setting) {
            const guncamera::Progress p = guncamera::progress(n);
            if (p.done) {
                g.camera = p.exposure >= 0 || p.noCamera ? Camera::Set : Camera::Unseen;
                std::fprintf(stderr, "[guncal] gun %d: %s\n", n + 1,
                             p.noCamera          ? "no camera to set"
                             : p.exposure >= 0   ? "camera set"
                                                 : "the border seen at no exposure");
            }
        }
        waiting = waiting || g.camera == Camera::Waiting;
        setting = setting || g.camera == Camera::Setting;
        set = set || g.camera == Camera::Set;
        unseen = unseen || g.camera == Camera::Unseen;
        const lightgun::Gun aim = lightgun::gun(n);
        v.aimShown[n] = aim.present && aim.seen;
        v.aim[n][0] = aim.x;
        v.aim[n][1] = aim.y;
    }
    // While Sinden holds an aim, the words alone: its trigger is Sinden's.
    const bool settled = !held && !waiting && !setting;
    v.line = held       ? View::Line::None
             : setting  ? View::Line::Setting
             : settled && !set && unseen ? View::Line::Unseen
                                         : View::Line::None;
    v.prompt = !settled  ? View::Prompt::None
               : set     ? View::Prompt::Finish
               : unseen  ? View::Prompt::TryAgain
                         : View::Prompt::None;
    gunCal.view = v;
}

bool App::gunCalibrationTakes(const SDL_Event& e) {
    using Camera = GunCalibration::Camera;
    using View = GunCalibration::View;
    if (!gunCal.open()) return false;
    bool a = false, b = false;
    int from = -1;   // the gun that pressed, -1 for a pad or the keyboard
    switch (e.type) {
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            from = lightgun::gunOf(e.gbutton.which);
            a = e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH;
            b = e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST;
            break;
        case SDL_EVENT_KEY_DOWN:
            if (e.key.key == SDLK_POWER || e.key.key == SDLK_SLEEP) return false;
            if (e.key.repeat) return true;
            a = e.key.key == SDLK_RETURN;
            b = e.key.key == SDLK_ESCAPE || e.key.key == SDLK_BACKSPACE;
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
        case SDL_EVENT_KEY_UP:
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            return true;
        default:
            return false;
    }
    if (!a && !b) return true;
    gunCal.gunInUse = from >= 0;
    // A GUN SINDEN'S SOFTWARE IS CALIBRATING ends only from that gun.
    int heldBy = -1;
    for (int g = 0; g < lightgun::kMaxGuns && heldBy < 0; ++g)
        if (lightgun::parked(g)) heldBy = g;
    if (b) {
        if (heldBy >= 0 && from != heldBy) return true;
        sound::play(sound::Cue::Back);
        closeGunCalibration(from >= 0 ? "the gun's pump" : "Back");
        return true;
    }
    if (from >= 0 && lightgun::parkedLately(from, kShotLetGoMs)) {
        std::fprintf(stderr, "[guncal] gun %d shot with its aim held by Sinden: Sinden's "
                             "calibration\n",
                     from + 1);
        return true;
    }
    if (heldBy >= 0) return true;
    switch (gunCal.view.prompt) {
        case View::Prompt::Finish:
            sound::play(sound::Cue::Activate);
            closeGunCalibration("finished");
            break;
        case View::Prompt::TryAgain:
            sound::play(sound::Cue::Activate);
            for (GunCalibration::Gun& g : gunCal.guns)
                if (g.camera == Camera::Unseen) {
                    g.camera = Camera::Waiting;
                    g.waitingSince = lightgun::clockMs();
                }
            std::fprintf(stderr, "[guncal] trying again\n");
            break;
        default:
            break;
    }
    return true;
}

void App::drawGunCalibration(float sc) {
    using View = GunCalibration::View;
    const float alpha = gunCal.shown.value();
    if (!gunCal.open() || alpha <= 0.001f) return;
    const View& v = gunCal.view;
    const float w = ui::kCanvasWidth, h = ui::kCanvasHeight;
    // Black, so the border is the one bright frame the camera finds.
    renderer.draw(ui::Rect{0, 0, w, h, 0, ui::Color::black(alpha)});
    renderer.setContentAlpha(alpha);
    drawGunBorder(gunBorderEdge(static_cast<int>(std::lround(sc * h))));
    // THE TARGET: two rings and a dot at the middle, grey enough that the
    // border stays the brightest thing the camera sees.
    const float cx = w * 0.5f, cy = h * 0.5f;
    const ui::Color ring = ui::Color::white(0.7f);
    for (const float d : {220.0f, 120.0f}) {
        ui::Rect r{cx - d * 0.5f, cy - d * 0.5f, d, d, d * 0.5f, ui::Color::white(0)};
        r.border = 6.0f;
        r.borderColor = ring;
        renderer.draw(r);
    }
    renderer.draw(ui::Rect{cx - 9.0f, cy - 9.0f, 18.0f, 18.0f, 9.0f, ring});

    // THE WORDS, each in a place of its own, so a line that comes or goes
    // moves no other.
    auto centred = [&](const char* s, ui::TextStyle st, float base, ui::Color c) {
        text.draw(renderer, s, (w - text.measure(s, st, sc)) * 0.5f, base, st, c, sc);
    };
    centred(kAim, ui::TextStyle::Title3, 735.0f, ui::Color::white(0.92f));
    centred(kHold1, ui::TextStyle::Callout, 790.0f, ui::Color::white(0.72f));
    centred(kHold2, ui::TextStyle::Callout, 832.0f, ui::Color::white(0.72f));
    if (v.line == View::Line::Setting)
        centred("Setting the camera for this room", ui::TextStyle::Callout, 905.0f,
                ui::Color::white(0.5f));
    else if (v.line == View::Line::Unseen)
        centred("Couldn't see the screen", ui::TextStyle::Callout, 905.0f,
                ui::Color::white(0.92f));
    const float promptBase = 975.0f;
    if (v.prompt != View::Prompt::None) {
        const bool finish = v.prompt == View::Prompt::Finish;
        if (gunCal.gunInUse)
            centred(finish ? "Pull the trigger to finish" : "Pull the trigger to try again",
                    ui::TextStyle::Title3, promptBase, ui::Color::white(0.92f));
        else
            drawPressPrompt(renderer, text, sc, "Press", finish ? "to finish" : "to try again",
                            promptBase, 1.0f);
    }

    // EACH GUN'S CROSSHAIR, over the rest, in its own colour and ringed in
    // black so it shows on the target and the border too.
    for (int n = 0; n < lightgun::kMaxGuns; ++n) {
        if (!v.aimShown[n]) continue;
        const float x = v.aim[n][0] * w, y = v.aim[n][1] * h;
        const float d = 60.0f, arm = 22.0f, thick = 5.0f;
        ui::Rect shade{x - d * 0.5f - 3.0f, y - d * 0.5f - 3.0f, d + 6.0f, d + 6.0f,
                       d * 0.5f + 3.0f, ui::Color::white(0)};
        shade.border = thick + 6.0f;
        shade.borderColor = ui::Color::black(0.8f);
        renderer.draw(shade);
        ui::Rect r{x - d * 0.5f, y - d * 0.5f, d, d, d * 0.5f, ui::Color::white(0)};
        r.border = thick;
        r.borderColor = kGunColour[n];
        renderer.draw(r);
        // A short arm out of the ring on each side, and a dot at its middle.
        renderer.draw(ui::Rect{x - d * 0.5f - arm, y - thick * 0.5f, arm, thick, 0, kGunColour[n]});
        renderer.draw(ui::Rect{x + d * 0.5f, y - thick * 0.5f, arm, thick, 0, kGunColour[n]});
        renderer.draw(ui::Rect{x - thick * 0.5f, y - d * 0.5f - arm, thick, arm, 0, kGunColour[n]});
        renderer.draw(ui::Rect{x - thick * 0.5f, y + d * 0.5f, thick, arm, 0, kGunColour[n]});
        renderer.draw(ui::Rect{x - 5.0f, y - 5.0f, 10.0f, 10.0f, 5.0f, kGunColour[n]});
    }
    renderer.setContentAlpha(1.0f);
}
