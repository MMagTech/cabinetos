// Four players through each console's own adapter. See multitap.h.

#include "multitap.h"

#include <cstdio>

namespace multitap {

namespace {

// RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, n), as libretro.h makes it.
constexpr unsigned joypadSubclass(unsigned n) { return ((n + 1) << 8) | 1u; }
// Snes9x's "Multitap" (libretro/libretro.cpp, RETRO_DEVICE_JOYPAD_MULTITAP).
constexpr unsigned kSnesMultitap = joypadSubclass(0);
// FCEUmm's "Gamepad", where its "Auto" is the plain joypad
// (src/drivers/libretro/libretro.c, RETRO_DEVICE_GAMEPAD).
constexpr unsigned kNesGamepad = joypadSubclass(1);

const char* systemName(const std::string& core) {
    if (core == "pcsx_rearmed") return "PlayStation";
    if (core == "beetle_saturn") return "Saturn";
    if (core == "snes9x") return "SNES";
    if (core == "fceumm") return "NES";
    if (core == "pcsx2") return "PlayStation 2";
    return nullptr;
}

// Why the adapter stays out, or null when it goes in.
const char* whyNot(const Start& s) {
    if (s.streaming) return "Remote Play is on";
    if (s.gunGame) return "a light-gun game";
    if (s.guitar) return "a guitar is seated";
    if (s.players < 3) return s.players == 1 ? "1 player" : "2 players";
    return nullptr;
}

Plan gNow;
bool gPlaying = false;
bool gOutForPlayers = false;
bool gJoinSaid = false;
unsigned gReadSaid = 0;  // ports 3 and 4 already said read, one bit each

}  // namespace

bool takesAdapter(const std::string& core) { return systemName(core) != nullptr; }

Plan decide(const Start& s) {
    Plan p;
    const char* name = systemName(s.core);
    if (!name) return p;
    if (const char* why = whyNot(s)) {
        p.line = std::string("[multitap] ") + name + ": no adapter, " + why;
        return p;
    }
    if (s.core == "pcsx_rearmed") {
        p.adapter = "the PlayStation Multitap in port 1";
        p.options["pcsx_rearmed_multitap"] = "port 1";
        p.secondSocket = 4;
    } else if (s.core == "beetle_saturn") {
        p.adapter = "the Saturn 6 Player adapter in port 2";
        p.options["beetle_saturn_multitap_port2"] = "enabled";
    } else if (s.core == "snes9x") {
        p.adapter = "the SNES Super Multitap in port 2";
        p.portDevice[1] = kSnesMultitap;
    } else if (s.core == "fceumm") {
        p.adapter = "the NES Four Score";
        p.portDevice[2] = p.portDevice[3] = kNesGamepad;
    } else {
        p.adapter = "a PlayStation 2 Multitap in each port";
        p.ps2 = true;
    }
    p.core = s.core;
    p.line = std::string("[multitap] ") + name + ": " + std::to_string(s.players) +
             " players, " + p.adapter + "; players 3 and 4 in ports 3 and 4";
    return p;
}

const Plan& begin(const Start& start) {
    gNow = decide(start);
    gPlaying = true;
    gOutForPlayers = takesAdapter(start.core) && start.players < 3 && !start.streaming &&
                     !start.gunGame && !start.guitar;
    gJoinSaid = false;
    gReadSaid = 0;
    if (!gNow.line.empty()) std::fprintf(stderr, "%s\n", gNow.line.c_str());
    return gNow;
}

void done() {
    gNow = Plan{};
    gPlaying = false;
    gOutForPlayers = false;
    gJoinSaid = false;
    gReadSaid = 0;
}

unsigned portDevice(unsigned port) {
    return gPlaying && port < kPorts ? gNow.portDevice[port] : 0;
}

int copyOf(unsigned port) {
    return gPlaying && gNow.secondSocket >= 0 && port == static_cast<unsigned>(gNow.secondSocket)
               ? 1
               : -1;
}

bool tellPortsAfterState() { return gPlaying && gNow.core == "beetle_saturn"; }

bool ps2() { return gPlaying && gNow.ps2; }

void read(unsigned port) {
    if (!gPlaying || gNow.core != "pcsx_rearmed" || (port != 2 && port != 3) ||
        (gReadSaid >> port) & 1u)
        return;
    gReadSaid |= 1u << port;
    std::fprintf(stderr, "[multitap] the game reads player %u's port\n", port + 1);
}

void joined(int players) {
    if (!gOutForPlayers || gJoinSaid || players < 3) return;
    gJoinSaid = true;
    std::fprintf(stderr,
                 "[multitap] player %d joined during the game: the adapter goes in when the "
                 "game is started again\n",
                 players);
}

int test() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++failures;
    };
    auto start = [](const char* core, int players) {
        Start s;
        s.core = core;
        s.players = players;
        return s;
    };
    // NOTHING GOES IN: the plan is the plain one, every port the usual pad.
    auto none = [](const Plan& p) {
        if (!p.adapter.empty() || !p.options.empty() || p.ps2 || p.secondSocket >= 0)
            return false;
        for (unsigned d : p.portDevice)
            if (d) return false;
        return true;
    };
    const char* five[] = {"pcsx_rearmed", "beetle_saturn", "snes9x", "fceumm", "pcsx2"};

    std::printf("1 or 2 players, a guitar, a gun, Remote Play: nothing changes\n");
    for (const char* core : five) {
        const std::string c = core;
        check(none(decide(start(core, 1))), (c + ": 1 player, no adapter").c_str());
        check(none(decide(start(core, 2))), (c + ": 2 players, no adapter").c_str());
        Start guitar = start(core, 4);
        guitar.guitar = true;
        check(none(decide(guitar)), (c + ": 4 players with a guitar, no adapter").c_str());
        Start gun = start(core, 3);
        gun.gunGame = true;
        check(none(decide(gun)), (c + ": a light-gun game with 3 players, no adapter").c_str());
        Start stream = start(core, 4);
        stream.streaming = true;
        check(none(decide(stream)), (c + ": Remote Play with 4 players, no adapter").c_str());
    }

    std::printf("LinkUp: two players, whatever the TV has on\n");
    check(none(decide(start("snes9x", 2))), "a LinkUp game counts 2 players, no adapter");

    std::printf("Every other system: nothing, not even a line\n");
    for (const char* core : {"genesis_plus_gx", "flycast", "mupen64plus", "dolphin", "opera",
                             "beetle_pce_fast", "mame_libretro", "fbneo_libretro", "picodrive"}) {
        const Plan p = decide(start(core, 4));
        check(none(p) && p.line.empty(), (std::string(core) + ": 4 players, untouched").c_str());
    }

    std::printf("3 or 4 players: the adapter goes in, players 3 and 4 in ports 3 and 4\n");
    for (int n : {3, 4}) {
        const std::string four = std::to_string(n) + " players";
        const Plan ps1 = decide(start("pcsx_rearmed", n));
        check(ps1.secondSocket == 4 && decide(start("beetle_saturn", n)).secondSocket < 0 &&
                  decide(start("snes9x", n)).secondSocket < 0 &&
                  decide(start("fceumm", n)).secondSocket < 0,
              ("PlayStation alone, " + four + ": player 2 also in the second socket (port 5)")
                  .c_str());
        check(ps1.options.size() == 1 && ps1.options.at("pcsx_rearmed_multitap") == "port 1" &&
                  !ps1.portDevice[0] && !ps1.portDevice[1] && !ps1.portDevice[2] &&
                  !ps1.portDevice[3] && !ps1.ps2,
              ("PlayStation, " + four + ": pcsx_rearmed_multitap port 1, the ports as before")
                  .c_str());
        const Plan saturn = decide(start("beetle_saturn", n));
        check(saturn.options.size() == 1 &&
                  saturn.options.count("beetle_saturn_multitap_port2") &&
                  saturn.options.at("beetle_saturn_multitap_port2") == "enabled" &&
                  !saturn.portDevice[0] && !saturn.portDevice[1] && !saturn.portDevice[2] &&
                  !saturn.portDevice[3] && !saturn.ps2,
              ("Saturn, " + four + ": beetle_saturn_multitap_port2 enabled, port 1 a pad").c_str());
        const Plan snes = decide(start("snes9x", n));
        check(snes.options.empty() && snes.portDevice[0] == 0 && snes.portDevice[1] == 0x101 &&
                  snes.portDevice[2] == 0 && snes.portDevice[3] == 0,
              ("SNES, " + four + ": the Super Multitap (0x101) in port 2, port 1 a pad").c_str());
        const Plan nes = decide(start("fceumm", n));
        check(nes.options.empty() && nes.portDevice[0] == 0 && nes.portDevice[1] == 0 &&
                  nes.portDevice[2] == 0x201 && nes.portDevice[3] == 0x201,
              ("NES, " + four + ": the Four Score, Gamepad (0x201) in ports 3 and 4").c_str());
        const Plan ps2 = decide(start("pcsx2", n));
        check(ps2.ps2 && ps2.options.empty(),
              ("PlayStation 2, " + four + ": PCSX2's multitaps").c_str());
    }

    std::printf("The game now playing\n");
    begin(start("snes9x", 4));
    check(portDevice(1) == 0x101 && portDevice(0) == 0 && portDevice(7) == 0,
          "a 4-player SNES game: port 2 is the multitap, no other port changes");
    done();
    check(portDevice(1) == 0, "after the game, no port is the adapter's");
    begin(start("pcsx_rearmed", 4));
    read(2);
    read(2);
    read(3);
    check(gReadSaid == 0b1100u, "PlayStation: player 3's and player 4's ports said read, once each");
    done();
    begin(start("pcsx_rearmed", 2));
    read(2);
    check(gReadSaid == 0, "PlayStation without the adapter: nothing said read");
    done();
    begin(start("snes9x", 4));
    read(2);
    check(gReadSaid == 0, "SNES, whose core reads every port: nothing said read");
    done();
    begin(start("pcsx_rearmed", 3));
    check(copyOf(4) == 1 && copyOf(1) < 0 && copyOf(3) < 0,
          "a 3-player PlayStation game: port 5 answers as player 2's pad");
    done();
    check(copyOf(4) < 0, "after it, port 5 is nobody's");
    begin(start("pcsx_rearmed", 2));
    check(copyOf(4) < 0, "a 2-player PlayStation game: port 5 is nobody's, as before");
    done();
    begin(start("beetle_saturn", 4));
    bool noCopy = true;
    for (unsigned port = 0; port < 8; ++port)
        if (copyOf(port) >= 0) noCopy = false;
    check(noCopy && tellPortsAfterState(),
          "a 4-player Saturn game: no port is a copy of player 2, every port told again after a state");
    done();
    begin(start("beetle_saturn", 2));
    check(!tellPortsAfterState(), "a 2-player Saturn game: nothing told after a state, as before");
    done();
    begin(start("pcsx_rearmed", 4));
    check(!tellPortsAfterState(), "PlayStation: nothing told again after a state");
    done();
    begin(start("fceumm", 2));
    check(gOutForPlayers, "a 2-player NES game: a third player joining is said");
    joined(3);
    check(gJoinSaid && portDevice(2) == 0, "said once, the adapter still out until a restart");
    done();
    Start guitar = start("pcsx2", 2);
    guitar.guitar = true;
    begin(guitar);
    check(!gOutForPlayers, "a guitar game: a third player joining is not said");
    done();

    std::printf("%s\n", failures ? "multitap test: FAILED" : "multitap test: all ok");
    return failures ? 1 : 0;
}

}  // namespace multitap
