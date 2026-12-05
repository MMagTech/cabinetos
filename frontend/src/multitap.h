// Four players through each console's own adapter (multitap), decided with
// MMagTech 2026-12-04 (docs/decisions/2026-12-04-four-player-adapters.md).
//
// THE FIVE SYSTEMS whose real console took four players only through an
// adapter: PlayStation, PlayStation 2, Saturn, SNES and NES. Every other
// system already takes four players without one, or (Genesis, for now) keeps
// its two, and nothing here touches it. Genesis waits because its games take
// two different adapters, and Sega's in either port (the decision file).
//
// ONE RULE, NO LIST OF GAMES. The adapter goes in only when, as the game
// starts:
// - someone is in seat 3 or 4;
// - no guitar is seated and the game is no light-gun game;
// - Remote Play is not streaming.
// Otherwise every port and every option is exactly as before this file. A
// LinkUp game has two players (players::Seats::count), so it never reaches
// three. A player who joins mid-game is heard once the game is started again.
//
// ONLY EMULATOR SETTINGS CHANGE, never emulator code: a core option for
// PCSX ReARMed and Beetle Saturn, the device the core offers in a port for
// Snes9x and FCEUmm, and PCSX2's own multitap setting (frontend/ps2). Read at
// our pins, 2026-12-04:
// - PlayStation: pcsx_rearmed_multitap "port 1"; players 1 to 4 read ports 1
//   to 4. Memory cards are the two of before.
// - Saturn: beetle_saturn_multitap_port1 "enabled"; the core then names
//   seven ports, players 1 to 4 in ports 1 to 4.
// - PLAYER 2 IS ALSO IN THE CONSOLE'S SECOND SOCKET on both, as on PS2: with
//   the adapter in port 1 the core reads that socket from another port
//   (PCSX ReARMed's 5th, libretro/pad.c PAD2_startPoll; Beetle Saturn's 7th,
//   mednafen/ss/smpc.c MapPorts), so a two-player game started with a third
//   controller on still hears player 2 there (secondSocket, copyOf).
// - SNES: the Super Multitap in SNES port 2, as Super Bomberman takes it;
//   player 1 in port 1, players 2 to 4 in the tap, ports 2 to 4.
// - NES: the Four Score, FCEUmm's "Gamepad" in ports 3 and 4. Its "Auto",
//   the plain joypad, is a Four Score player only in a game on FCEUmm's own
//   list.
// - PlayStation 2: PCSX2's multitaps, one in each port, players 2 to 4 in
//   both, since its games differ on the port (frontend/ps2/CabinetPS2Slots.h).
//
// WHAT A REPORT SAYS. Each start of a game on the five says, in one line
// beginning "[multitap]", whether the adapter went in and why, and where
// players 3 and 4 are; the diagnostic report keeps every line of a game
// (cabinetos-report, section_games). A third player arriving mid-game says
// it is heard after a restart. On PlayStation, the first time the game reads
// player 3's or player 4's port it says so once (read): PCSX ReARMed reads
// the tap's other pads only when the game asks for them (libpcsxcore/pad.c,
// PAD1_startPoll), so a report of "player 3 does nothing" with no such line
// is a game that never looked there, not a controller fault. The other cores
// read every port every frame, and PCSX2 reads its pads inside itself, so
// they have no such line.

#pragma once

#include <map>
#include <string>

namespace multitap {

constexpr int kPorts = 4;

// What the game starts with (launch.cpp, App::loadLaunchedGame).
struct Start {
    std::string core;       // the libretro core's name, or "pcsx2"
    int players = 1;        // players::count()
    bool guitar = false;    // a guitar is seated as one of them (guitar::seated)
    bool gunGame = false;   // a light-gun game (the lists, or PCSX2's own)
    bool streaming = false; // Remote Play (players::streaming)
};

// What goes in. `adapter` is empty when nothing does, and then the rest is
// empty too: every port and option as before.
struct Plan {
    std::string adapter;                        // for the log line: "the SNES Super Multitap"
    std::map<std::string, std::string> options; // core options to set
    unsigned portDevice[kPorts] = {};           // per port, 0 for the usual pad
    bool ps2 = false;                           // PCSX2's multitaps, one in each port
    int secondSocket = -1;                      // the port player 2 is copied to, or -1
    std::string core;                           // the core it is for, when one goes in
    std::string line;                           // the "[multitap]" line said
};

// The rule. No SDL, no core: `--multitap-test` walks every case.
Plan decide(const Start& start);

// Whether the core is one of the five's.
bool takesAdapter(const std::string& core);

// THE GAME NOW PLAYING: decides, says the line, and keeps the plan for
// joined() and portDevice(). `done()` forgets it as the game ends.
const Plan& begin(const Start& start);
void done();

// The device for port `port` of the game now playing, or 0 for the usual pad
// (Core::loadGame, Core::setPlayers).
unsigned portDevice(unsigned port);

// The port whose pad and rumble are player 2's copy (Plan::secondSocket) in
// the game now playing: 1, player 2's own port; or -1 for any other port.
int copyOf(unsigned port);

// Whether each port must be told again what it holds after a state loads:
// Beetle Saturn puts back the devices a state was made with (input.c at our
// pin, input_StateActionDevices), so a state made with two players would
// empty the second socket that holds player 2's copy (Core::loadState).
bool tellPortsAfterState();

// Whether PCSX2's multitaps go in for the game now playing
// (Core::startPs2Game).
bool ps2();

// The core read port `port` (Core's inputState): on PlayStation, with the
// adapter in, said once for player 3's and once for player 4's.
void read(unsigned port);

// The players now, each frame of a game: a third or fourth arriving while
// the adapter is out is said once, heard after a restart.
void joined(int players);

int test();

}  // namespace multitap
