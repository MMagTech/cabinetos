// The light guns' calibration screen (#575 rules 12 and 13): over everything,
// a game paused under it, opened by Settings' Light gun calibration row or by
// a gun's D-pad held left three seconds, in the menus or in any game. Sinden's
// software runs while it is open (gunaim.h): opened anywhere but a light-gun
// game, its copies start as it opens, so the guns aim about three seconds
// later, and Sinden's software never saw the hold that opened it; the words
// below ask for it again.
//
// WHAT IT SHOWS, the whole time it is open: the border around a black screen,
// a target at its middle, and a crosshair for each gun plugged in that
// Sinden's software aims, in that gun's own colour, where the gun points;
// and the words "Aim at the target
// with the gun's sights. If the crosshair isn't on the target, hold the D-pad
// left for 3 seconds, then aim at the target and pull the trigger." This is
// the console's own setup screen, so it shows crosshairs, which games never
// do (#575: the gun aims for real); and it says how to re-aim a gun, which
// nothing else on the console does (rule 13: in a game the hold works with
// nothing on screen about it). docs/decisions/2026-11-28-light-gun-calibration-screen.md.
//
// THE CAMERA IS SET QUIETLY, and only for a gun in use: one aimed at the
// screen for a second, or whose trigger is pulled while its camera cannot
// see the screen. A gun lying idle is never swept and never shows a failure.
// While its camera is set (guncamera.h) the target's outer ring fills in the
// gun's colour, where the player is looking (the inner ring for gun 2 while
// gun 1's fills the outer), over one small line, "Setting the camera for
// this room"; the exposures that cannot see the border lose the aim, so its
// crosshair stays, dimmed, where the gun was last seen on the screen, and is
// live again once the camera is set. Then the target's middle becomes a
// check, and "Pull the trigger to finish" (Press (A) to finish to a pad).
// When no gun's camera saw the border at any exposure, "Couldn't see the
// screen" and "Pull the trigger to try again"; when no gun's camera could be
// set (none the console can reach, or one that refused an exposure or left
// USB in the sweep), "Couldn't set the camera" and the same.
//
// THE FINISH: the check with "Camera set for this room" for half a second,
// then the screen closes with the pause menu's own fade
// (design::kOverlayFade), into a game too. Every close fades the same way.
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
#include "panels.h"
#include "screenparts.h"
#include "sound.h"

using namespace design;   // NOLINT: the design system's names (design.h, motion.h, card.h)

namespace {

static_assert(lightgun::kMaxGuns == 2, "App::GunCalibration holds two guns");

// A gun aimed at the screen this long, its reading on it all the while, has
// its camera set.
constexpr int64_t kAimedMs = 1000;
// The shot that sets Sinden's calibration can come in the same report as the
// aim it lets go of: a shot this soon after the aim left the middle is still
// Sinden's.
constexpr int64_t kShotLetGoMs = 500;
// How long after the hold the log waits for Sinden's software to hold the
// aim at the middle before it says Sinden is not calibrating: its own three
// seconds start from the same press as the console's.
constexpr int64_t kSindenHoldsMs = 1500;
// How long the finish shows before the screen fades away.
constexpr int64_t kFinishMs = 500;

// Each gun's own colour: gun 1 the console's cyan, gun 2 its amber.
const ui::Color kGunColour[2] = {ui::palette::kScreenCyan, ui::palette::kMarqueeAmber};

// The target's two rings, across, and the width of their line.
constexpr float kOuter = 220.0f, kInner = 120.0f, kRingLine = 6.0f;
constexpr float kPi = 3.14159265f;

// A RING `d` ACROSS FILLED A SHARE `f`, clockwise from the top, over the
// target's own ring of that size: dots stamped along the middle of its line,
// a little wider than it, as Downloads' tick stamps its check (the renderer
// draws no arcs).
void fillRing(ui::Renderer& r, float cx, float cy, float d, float f, ui::Color c) {
    const float radius = d * 0.5f - kRingLine * 0.5f;
    const float dot = kRingLine + 3.0f;
    const float len = 2.0f * kPi * radius * std::clamp(f, 0.0f, 1.0f);
    const int n = static_cast<int>(len / 1.5f);
    for (int i = 0; i <= n; ++i) {
        const float a = -kPi * 0.5f + (n ? len / radius * i / n : 0.0f);
        const float x = cx + radius * std::cos(a), y = cy + radius * std::sin(a);
        r.draw(ui::Rect{x - dot * 0.5f, y - dot * 0.5f, dot, dot, dot * 0.5f, c});
    }
}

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
        gunCal.finishUntil = -1;
        gunCal.gunInUse = gun >= 0 || lastPressFromGun;
        // A direction held in the menus as the D-pad was held left stops
        // repeating behind the screen; every press is the screen's now.
        letGoOfHeld();
        // The pause menu's own fade, in and out.
        gunCal.shown.smooth = true;
        gunCal.shown.retarget(1.0f, kOverlayFade);
        sound::play(sound::Cue::Activate);
    }
    if (gun >= 0 && gun < lightgun::kMaxGuns) {
        // A HOLD: this gun's camera waits until Sinden's software lets go of
        // its aim, if it holds it.
        GunCalibration::Gun& g = gunCal.guns[gun];
        if (g.camera == Camera::Setting) guncamera::cancel(gun);
        g = GunCalibration::Gun{Camera::Waiting, t};
        g.heldAt = t;
        gunCal.gunInUse = true;
        gunCal.finishUntil = -1;
        gunCal.view.finished = false;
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
    gunCal.finishUntil = -1;
    // It fades out over whatever is behind it, a game going again included,
    // as the pause menu does; what it shows stays as it was meanwhile.
    gunCal.shown.smooth = true;
    gunCal.shown.retarget(0.0f, kOverlayFade);
    gunCal.capture = false;
}

void App::followGunCalibration(float dt) {
    using Camera = GunCalibration::Camera;
    using View = GunCalibration::View;
    gunCal.shown.tick(dt);
    if (!gunCal.open()) return;
    const int64_t t = lightgun::clockMs();
    if (gunCal.finishUntil >= 0) {
        if (t >= gunCal.finishUntil) closeGunCalibration("finished");
        return;
    }
    if (gunCal.capture) return;
    const unsigned plugged = lightgun::plugged();
    if (plugged == 0) {
        closeGunCalibration("no gun is plugged in");
        return;
    }
    View v;
    bool setting = false, set = false, unseen = false, notSet = false, held = false;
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
        // says nothing of it then. Set for a gun aimed at the screen; one
        // never aimed waits, with nothing said of it.
        if (parked) {
            if (g.camera == Camera::Setting) {
                guncamera::cancel(n);
                g.camera = Camera::Waiting;
            }
            if (g.camera == Camera::Waiting) g.waitingSince = t;
        } else if (g.camera == Camera::Waiting) {
            const lightgun::Sight s = lightgun::sight(n, t - kAimedMs);
            if (t - g.waitingSince >= kAimedMs && s.offMs == 0 && s.onMs >= kAimedMs - 100) {
                std::fprintf(stderr, "[guncal] gun %d aimed at the screen: setting its camera\n",
                             n + 1);
                g.camera = Camera::Setting;
                guncamera::calibrate(n);
            }
        } else if (g.camera == Camera::Setting) {
            const guncamera::Progress p = guncamera::progress(n);
            if (p.done) {
                g.camera = p.noCamera        ? Camera::NotSet
                           : p.exposure >= 0 ? Camera::Set
                                             : Camera::Unseen;
                std::fprintf(stderr, "[guncal] gun %d: %s\n", n + 1,
                             p.noCamera          ? "no camera to set"
                             : p.exposure >= 0   ? "camera set"
                                                 : "the border seen at no exposure");
            }
        }
        setting = setting || g.camera == Camera::Setting;
        set = set || g.camera == Camera::Set;
        unseen = unseen || g.camera == Camera::Unseen;
        notSet = notSet || g.camera == Camera::NotSet;
        // ITS CROSSHAIR: live, or while its camera is set, kept where the
        // gun was last seen on the screen, dimmed.
        const lightgun::Gun aim = lightgun::gun(n);
        if (aim.present && aim.seen) {
            g.last[0] = aim.x;
            g.last[1] = aim.y;
            g.haveLast = true;
        }
        if (g.camera == Camera::Setting) v.along[n] = guncamera::progress(n).along;
        const bool keep = g.camera == Camera::Setting && g.haveLast;
        v.aimShown[n] = aim.present && (aim.seen || keep);
        v.aimDim[n] = g.camera == Camera::Setting;
        v.aim[n][0] = aim.seen ? aim.x : g.last[0];
        v.aim[n][1] = aim.seen ? aim.y : g.last[1];
    }
    // While Sinden holds an aim, the words alone: its trigger is Sinden's. A
    // gun never aimed holds nothing up.
    const bool settled = !held && !setting;
    v.line = held       ? View::Line::None
             : setting  ? View::Line::Setting
             : settled && !set && unseen ? View::Line::Unseen
             : settled && !set && notSet ? View::Line::NotSet
                                         : View::Line::None;
    v.prompt = !settled           ? View::Prompt::None
               : set              ? View::Prompt::Finish
               : unseen || notSet ? View::Prompt::TryAgain
                                  : View::Prompt::None;
    v.check = v.prompt == View::Prompt::Finish;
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
    // Finishing: nothing more to press.
    if ((!a && !b) || gunCal.finishUntil >= 0) return true;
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
    // A GUN SHOOTING AT A SCREEN ITS CAMERA CANNOT SEE is in use, and has its
    // camera set at once, as when "Pull the trigger to try again" asks.
    if (from >= 0) {
        GunCalibration::Gun& g = gunCal.guns[from];
        if ((g.camera == Camera::Waiting || g.camera == Camera::Unseen ||
             g.camera == Camera::NotSet) &&
            !lightgun::gun(from).seen) {
            std::fprintf(stderr, "[guncal] gun %d shot with the screen unseen: setting its "
                                 "camera\n",
                         from + 1);
            sound::play(sound::Cue::Activate);
            g.camera = Camera::Setting;
            guncamera::calibrate(from);
            return true;
        }
    }
    switch (gunCal.view.prompt) {
        case View::Prompt::Finish:
            // THE FINISH, then the fade (followGunCalibration).
            sound::play(sound::Cue::Activate);
            gunCal.finishUntil = lightgun::clockMs() + kFinishMs;
            gunCal.view.finished = true;
            std::fprintf(stderr, "[guncal] finishing\n");
            break;
        case View::Prompt::TryAgain:
            sound::play(sound::Cue::Activate);
            for (GunCalibration::Gun& g : gunCal.guns)
                if (g.camera == Camera::Unseen || g.camera == Camera::NotSet) {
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
    // Drawn while it shows at all: it fades out after it closes.
    const float alpha = gunCal.shown.value();
    if (alpha <= 0.001f) return;
    const View& v = gunCal.view;
    const float w = ui::kCanvasWidth, h = ui::kCanvasHeight;
    // Black, so the border is the one bright frame the camera finds.
    renderer.draw(ui::Rect{0, 0, w, h, 0, ui::Color::black(alpha)});
    renderer.setContentAlpha(alpha);
    drawGunBorder(gunBorderEdge(static_cast<int>(std::lround(sc * h))));
    const float cx = w * 0.5f, cy = h * 0.5f;
    auto centred = [&](const char* s, ui::TextStyle st, float base, ui::Color c) {
        text.draw(renderer, s, (w - text.measure(s, st, sc)) * 0.5f, base, st, c, sc);
    };
    // THE TARGET: two rings and a dot at the middle, grey enough that the
    // border stays the brightest thing the camera sees; once a camera is set,
    // the outer ring around a check.
    const ui::Color ring = ui::Color::white(0.7f);
    auto circle = [&](float d) {
        ui::Rect r{cx - d * 0.5f, cy - d * 0.5f, d, d, d * 0.5f, ui::Color::white(0)};
        r.border = kRingLine;
        r.borderColor = ring;
        renderer.draw(r);
    };
    circle(kOuter);
    if (v.check || v.finished) {
        // As bright as the rings, not white: the border stays the brightest
        // thing the camera sees while a gun is still aimed here.
        screens::Ctx ctx{renderer, text, images, sc, &cards};
        screens::drawTick(ctx, cx - kInner * 0.5f, cy, kInner, true, 0.75f);
    } else {
        circle(kInner);
        renderer.draw(ui::Rect{cx - 9.0f, cy - 9.0f, 18.0f, 18.0f, 9.0f, ring});
    }
    // HOW FAR EACH CAMERA IS SET, filling a ring clockwise from the top in
    // its gun's colour: the outer ring for the first gun being set, the inner
    // for the second.
    {
        int ringAt = 0;
        for (int n = 0; n < lightgun::kMaxGuns && !v.finished; ++n) {
            if (v.along[n] < 0.0f) continue;
            fillRing(renderer, cx, cy, ringAt++ == 0 ? kOuter : kInner, v.along[n],
                     kGunColour[n]);
        }
    }
    if (v.finished) {
        // THE FINISH: the words say what was done.
        centred("Camera set for this room", ui::TextStyle::Title3, 735.0f,
                ui::Color::white(0.92f));
        renderer.setContentAlpha(1.0f);
        return;
    }

    // THE WORDS, each in a place of its own, so a line that comes or goes
    // moves no other.
    centred(kAim, ui::TextStyle::Title3, 735.0f, ui::Color::white(0.92f));
    centred(kHold1, ui::TextStyle::Callout, 790.0f, ui::Color::white(0.72f));
    centred(kHold2, ui::TextStyle::Callout, 832.0f, ui::Color::white(0.72f));
    if (v.line == View::Line::Setting)
        centred("Setting the camera for this room", ui::TextStyle::Callout, 905.0f,
                ui::Color::white(0.5f));
    else if (v.line == View::Line::Unseen)
        centred("Couldn't see the screen", ui::TextStyle::Callout, 905.0f,
                ui::Color::white(0.92f));
    else if (v.line == View::Line::NotSet)
        centred("Couldn't set the camera", ui::TextStyle::Callout, 905.0f,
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
    // black so it shows on the target and the border too; dimmed while its
    // camera is set.
    for (int n = 0; n < lightgun::kMaxGuns; ++n) {
        if (!v.aimShown[n]) continue;
        const float x = v.aim[n][0] * w, y = v.aim[n][1] * h;
        const float d = 60.0f, arm = 22.0f, thick = 5.0f;
        ui::Color col = kGunColour[n];
        col.a = v.aimDim[n] ? 0.75f : 1.0f;
        ui::Rect shade{x - d * 0.5f - 3.0f, y - d * 0.5f - 3.0f, d + 6.0f, d + 6.0f,
                       d * 0.5f + 3.0f, ui::Color::white(0)};
        shade.border = thick + 6.0f;
        shade.borderColor = ui::Color::black(0.8f);
        renderer.draw(shade);
        ui::Rect r{x - d * 0.5f, y - d * 0.5f, d, d, d * 0.5f, ui::Color::white(0)};
        r.border = thick;
        r.borderColor = col;
        renderer.draw(r);
        // A short arm out of the ring on each side, and a dot at its middle.
        renderer.draw(ui::Rect{x - d * 0.5f - arm, y - thick * 0.5f, arm, thick, 0, col});
        renderer.draw(ui::Rect{x + d * 0.5f, y - thick * 0.5f, arm, thick, 0, col});
        renderer.draw(ui::Rect{x - thick * 0.5f, y - d * 0.5f - arm, thick, arm, 0, col});
        renderer.draw(ui::Rect{x - thick * 0.5f, y + d * 0.5f, thick, arm, 0, col});
        renderer.draw(ui::Rect{x - 5.0f, y - 5.0f, 10.0f, 10.0f, 5.0f, col});
    }
    renderer.setContentAlpha(1.0f);
}
