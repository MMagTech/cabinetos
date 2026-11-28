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
