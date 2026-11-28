// --program-gun-test: what an emulator of its own is told of the light guns
// (#575) in a light-gun game and in any other, with no gun, no program and no
// screen (standalone.h, gunTest).

#include "standalone.h"
#include "standalone_internal.h"

#include <cstdio>
#include <string>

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

    // ---- Which programs take the guns, and how
    check(takesGuns("sm2emu") && find("sm2emu")->guns == Guns::Virtual,
          "sm2-emu is handed the virtual guns");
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

    std::printf("%s\n", failures ? "program-gun test FAILED" : "program-gun test passed");
    return failures ? 1 : 0;
}

}  // namespace cab::standalone
