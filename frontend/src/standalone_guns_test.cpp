// --program-gun-test: what an emulator of its own is told of the light guns
// (#575) in a light-gun game and in any other, and the arithmetic of a gun on
// a stick, with no gun, no program and no screen (standalone.h, gunTest).

#include "standalone.h"
#include "standalone_internal.h"

#include "fileio.h"
#include "libretro.h"
#include "lightgun.h"
#include "quality.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace cab::standalone {

int gunTest() {
    using namespace detail;
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++failures;
    };
    auto has = [](const std::string& text, const char* line) {
        return text.find(std::string(line) + "\n") != std::string::npos;
    };
    auto near = [](float a, float b) { return std::fabs(a - b) < 1e-4f; };

    // ---- Which programs take the guns, and how
    check(takesGuns("sm2emu") && find("sm2emu")->guns == Guns::Virtual,
          "sm2-emu is handed the virtual guns");
    check(takesGuns("supermodel") && find("supermodel")->guns == Guns::Stick,
          "Supermodel takes each gun on its player's stick");
    check(!takesGuns("rpcs3") && !takesGuns("eden") && !takesGuns("fbneo_libretro") &&
              !takesGuns(""),
          "no other program is handed a gun, nor is a core by this rule");

    // ---- Model 2: sm2-emu's gun mode
    const std::string off = sm2emuGunLines(false);
    check(off == "lightgun = false\n", "sm2-emu's gun mode is off in a game no list calls a gun game");
    const std::string on = sm2emuGunLines(true);
    check(has(on, "lightgun = true") && has(on, "lightgun_crosshair = false") &&
              has(on, "lightgun_recoil = false") && has(on, "sinden_border = false") &&
              has(on, "lightgun_hide_flash = false"),
          "in a light-gun game it is on, with no crosshair, recoil or border of its own");
    check(has(on, "gun1_button_trigger = 272") && has(on, "gun1_button_reload = 273") &&
              has(on, "gun1_button_start = 274") && has(on, "gun1_button_coin = 257") &&
              has(on, "gun1_button_hat_up = 261") && has(on, "gun1_button_hat_right = 264") &&
              has(on, "gun2_button_trigger = 272") && has(on, "gun2_button_coin = 257"),
          "each gun's buttons by the virtual gun's codes, for both players");

    // ---- Chihiro: xemu-chihiro's pointers
    check(takesGuns("xemu-chihiro") && find("xemu-chihiro")->guns == Guns::Virtual,
          "xemu-chihiro is handed the virtual guns");
    check(gunButton(lightgun::kTrigger) == "1001" && gunButton(lightgun::kStart) == "1002" &&
              gunButton(lightgun::kSecond) == "1003" && gunButton(lightgun::kCoin) == "1006" &&
              gunButton(lightgun::kThird) == "1007",
          "each of a gun's buttons by the fork's number for that pointer button");
    check(chihiroGunIdentity(0) == "vidpid:1209:cab2" && chihiroGunIdentity(1) == "vidpid:1209:cab3",
          "and each player's gun named by the virtual gun's own ids, as the fork names it");

    // ---- Windows arcade boards: windowsarcadeloader's layer
    check(takesGuns("windowsarcadeloader") && find("windowsarcadeloader")->guns == Guns::Virtual &&
              find("windowsarcadeloader")->ownGunBorder,
          "windowsarcadeloader is handed the virtual guns and draws their border itself");
    const std::string walOn = windowsGunInput(true), walOff = windowsGunInput(false);
    check(has(walOn, "  guns_enabled: true") && has(walOn, "  guns_grab: false") &&
              has(walOn, "  guns_mouse: false") && has(walOff, "  guns_enabled: false"),
          "its gun reader on in a light-gun game, taking no mouse and grabbing nothing, and off "
          "in any other");
    const std::string envOn = windowsGunEnv(true, 3840, 2160);
    check(has(envOn, "  WAL_SINDEN_BORDER: \"1\"") &&
              has(envOn, "  WAL_SINDEN_BORDER_SIZE: \"1.1250\"") &&
              has(envOn, "  WAL_SINDEN_BORDER_COLOR: \"white\"") &&
              has(envOn, "  WAL_CROSSHAIR: \"0\""),
          "its border white and, on a 16:9 screen, 1.125% of the width, the console's 2% of the "
          "height; no crosshair");
    check(has(windowsGunEnv(true, 1920, 1200), "  WAL_SINDEN_BORDER_SIZE: \"1.2500\""),
          "on a 16:10 screen 1.25% of the width, still 2% of the height");
    const std::string envOff = windowsGunEnv(false, 3840, 2160);
    check(has(envOff, "  WAL_SINDEN_BORDER: \"0\"") && has(envOff, "  WAL_CROSSHAIR: \"0\"") &&
              envOff.find("BORDER_SIZE") == std::string::npos,
          "and in any other game no border and no crosshair");
    for (const Emulator* e : all())
        if (e->ownGunBorder && e->guns == Guns::None)
            check(false, "a program that draws the gun's border is one handed the guns");

    // ---- Model 3: where Supermodel draws, for the stick
    const GunPicture uhd = supermodelGunPictureIn(3840, 2160);
    check(near(uhd.x, 525.0f / 3840.0f) && near(uhd.w, 2790.0f / 3840.0f) && near(uhd.y, 0.0f) &&
              near(uhd.h, 1.0f) && !uhd.reloadsOff,
          "Supermodel's picture at 4K is the board's 496:384, 2790 pixels wide and centred");
    const GunPicture small = supermodelGunPictureIn(1280, 720);
    check(near(small.x, 175.0f / 1280.0f) && near(small.w, 930.0f / 1280.0f),
          "and in a smaller window the same share, in its own whole pixels");
    {
        const Emulator& m3 = *find("supermodel");
        const std::string save = home(m3) + "/gun-test-save";
        std::string err;
        auto written = [&](bool guns) {
            if (!prepareSupermodel(m3, "/nowhere/lostwsga.zip", save, 1, quality::Level{}, guns,
                                   &err))
                return std::string();
            const std::vector<uint8_t> b = cab::readBytes(home(m3) + "/Config/Supermodel.ini");
            return std::string(b.begin(), b.end());
        };
        const std::string with = written(true);
        check(has(with, "InputAnalogGunX = \"JOY1_RXAXIS,JOY1_XAXIS\"") &&
                  has(with, "InputAnalogGunY2 = \"JOY2_RYAXIS,JOY2_YAXIS\"") &&
                  has(with, "InputJoy1RXDeadZone = 0") && has(with, "InputJoy2RYDeadZone = 0") &&
                  has(with, "Crosshairs = 0"),
              "in a light-gun game each gun aims first on its player's right stick, read as it is, "
              "and a pad's left stick after it, with no crosshair");
        const std::string without = written(false);
        check(has(without, "InputAnalogGunX = \"JOY1_XAXIS\"") &&
                  without.find("DeadZone") == std::string::npos,
              "in any other game the mounted guns aim on the left stick alone, as before");
    }

    // ---- Gun 1 beside player 1's controller (rule 4)
    {
        using namespace lightgun;
        const uint32_t p = padPresses(kStart | kCoin | kUp | kTrigger | kSecond | kThird, false);
        check(p == ((1u << RETRO_DEVICE_ID_JOYPAD_START) | (1u << RETRO_DEVICE_ID_JOYPAD_SELECT) |
                    (1u << RETRO_DEVICE_ID_JOYPAD_UP)),
              "gun 1 presses player 1's Start, Select for its coin and the D-pad, never a button a "
              "program reads from the gun itself");
    }

    // ---- Lindbergh: where Linux Loader draws, for the stick
    check(takesGuns("linuxloader") && find("linuxloader")->guns == Guns::Stick,
          "Linux Loader takes each gun on its player's stick");
    // Within a pixel: the loader's own float sums can land a pixel short.
    auto px = [](float a, float b, float size) { return std::fabs(a - b) * size <= 1.01f; };
    const GunPicture hod4 = lindberghGunPictureOf(1280, 768, 2160, 3840, 2160);
    check(px(hod4.x, 120.0f / 3840.0f, 3840) && px(hod4.w, 3600.0f / 3840.0f, 3840) &&
              near(hod4.y, 0.0f) && near(hod4.h, 1.0f) && hod4.reloadsOff,
          "a 1280x768 game at 2160 lines on a 4K screen is 3600 wide and centred, and reloads off "
          "its picture");
    const GunPicture gsevo = lindberghGunPictureOf(640, 480, 0, 3840, 2160);
    check(px(gsevo.x, 480.0f / 3840.0f, 3840) && px(gsevo.w, 2880.0f / 3840.0f, 3840),
          "a 640x480 game at its own size is 4:3 across the screen's height");
    const GunPicture tall = lindberghGunPictureOf(1360, 768, 1080, 1280, 1024);
    check(near(tall.x, 0.0f) && near(tall.w, 1.0f) && px(tall.y, 150.0f / 1024.0f, 1024) &&
              px(tall.h, 723.0f / 1024.0f, 1024),
          "and on a screen narrower than the game, as wide as the screen with bars above and below");

    // ---- A gun on a stick
    check(stickOf(0.0f) == -32767 && stickOf(1.0f) == 32767 && stickOf(0.5f) == 0,
          "the picture's left edge is the stick full left, its right full right, its middle the "
          "middle");
    check(stickOf(-0.3f) == -32767 && stickOf(1.7f) == 32767,
          "a gun aimed past the picture holds the stick at that edge");
    check(offPicture(0.005f, 0.5f) && offPicture(0.5f, 0.995f) && !offPicture(0.02f, 0.98f) &&
              offPicture(-0.2f, 0.5f),
          "off the picture is within 1% of an edge or past it");

    std::printf("%s\n", failures ? "program-gun test FAILED" : "program-gun test passed");
    return failures ? 1 : 0;
}

}  // namespace cab::standalone
