// Sinden light guns (#575): finding them, reading them, and what each gun's
// buttons do in the menus and in a game. The console reads the guns itself,
// as wiiremote.cpp reads Wii Remotes; what a core is told of them is
// core_input.cpp's (Core::setGun), from the state here.
//
// WHAT A GUN IS HERE: a USB device whose product string is "SindenLightgun",
// read on the reference console on 2026-11-27. Never its id: our two report
// 16c0:0f01 and 16c0:0f02, another owner's two may share one, and both of
// ours carry the serial HIDLG. Each gun is a small hub (0424:2512) holding its
// camera on port 1 and the gun on port 2. The gun makes two input devices on
// one HID interface: "SindenLightgun Mouse", absolute, ABS_X and ABS_Y 0 to
// 32767 across the screen Sinden's border goes around, with BTN_LEFT, BTN_RIGHT
// and BTN_MIDDLE; and "SindenLightgun Keyboard", with KEY_1, KEY_5 and the
// arrow keys (KEY_2 and KEY_6 in place of KEY_1 and KEY_5 on a gun Sinden's
// software numbered 2; in the image each gun's own copy numbers it 1,
// system_files/usr/libexec/cabinetos-sinden). The two are paired by the USB
// device they hang from, and guns are told apart by the USB port they are in,
// never by device numbers or the order they came in.
//
// THE AIM IS SINDEN'S SOFTWARE'S, written to the gun over its serial port;
// this file only reads what the gun then reports, and it reports only on a
// change: a gun held still sends almost nothing, so no rule here judges
// "aiming" by how often it speaks.
//
// KEPT FROM EVERYTHING ELSE: each node is grabbed (EVIOCGRAB) as it is opened,
// so gamescope's libinput hears nothing of it while the console runs, and
// 72-cabinetos-light-gun.rules keeps libinput and SDL from it from the start.
// A gun's arrow keys never reach player 1's D-pad as keys (play.cpp) and its
// trigger never clicks anything; in a gun game whose gun 1 sits beside a pad,
// gun 1 presses that pad by its own answer (padPresses, rule 4).
//
// THE BUTTONS (#575 rule 10), as Sinden's own defaults set them, with or
// without Sinden's software running:
//
//   Trigger                 BTN_LEFT    menus: Select   game: shoot
//   Pump, or front left     BTN_RIGHT   menus: Back     game: second button
//   Front right             BTN_MIDDLE  menus: nothing  game: third button
//   Rear left               KEY_1 or 2  menus: Start    game: Start
//   Rear right              KEY_5 or 6  menus: nothing  game: coin or Select;
//                                       held a second, the pause menu
//   D-pad                   arrows      menus: moves    game: the D-pad
//
// THE REAR RIGHT BUTTON GOES TO A GAME AS IT IS LET GO: a tap is a coin, and a
// hold of a second opens the pause menu without spending one. In every game,
// a gun game or not, as a Wii Remote's HOME held is (rule 3).
//
// TWO GUNS (#575 rule 11): the first one on is gun 1, which is player 1's,
// and a gun that drops off USB and comes back gets its own number back, while
// the console runs (rule 6). When the console starts with both in, they are
// numbered as they were last time, remembered by their USB ports in
// config/settings.json ("lightgun_order").

#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace lightgun {

// At most two guns (#575 rule 11).
constexpr int kMaxGuns = 2;

// A gun's buttons, one bit each.
enum Button : uint16_t {
    kTrigger = 1u << 0,
    kSecond = 1u << 1,   // the pump, and the front left button
    kThird = 1u << 2,    // the front right button
    kStart = 1u << 3,    // the rear left button
    kCoin = 1u << 4,     // the rear right button, as a game is given it
    kUp = 1u << 5,
    kDown = 1u << 6,
    kLeft = 1u << 7,
    kRight = 1u << 8,
};

// One gun as a game sees it this frame.
struct Gun {
    bool present = false;
    // Where it aims, as a share of the screen the border goes around (the
    // console's whole canvas): 0 to 1 across and down. Measured on the first
    // day within 1% of the screen's height everywhere, uncalibrated, with
    // 0..32767 laid over the whole screen. Meaningful only while present.
    float x = 0.5f, y = 0.5f;
    uint16_t buttons = 0;
};

// Starts the thread that finds guns, keeps up with them coming and going, and
// reads them. A gun's node that cannot be opened yet, as one udev has just
// made, is tried again until it opens or goes. Idempotent.
void start();

// How many guns are plugged in now, and which: bit n for gun n + 1. Cheap.
int count();
unsigned plugged();

// Gun `n` (0 or 1) now. Cheap: a copy taken under the reader's lock, read
// once a frame by the game's input (App::readGameInput).
Gun gun(int n);

// WHERE THE GUN'S PRESSES GO. In the menus (nothing playing, or the pause
// menu over a game) its buttons are the console's own controller presses, as
// a Wii Remote's are: SDL gamepad events from a pad id no real pad has
// (isGun). In a game they are the game's alone, read by state through gun(),
// and nothing is pushed.
void setInMenus(bool inMenus);
// While any game runs, the console's or an emulator of its own: only then
// does the rear right button's hold open the pause menu (and, under it, close
// it, as a Wii Remote's HOME held does).
void setInGame(bool inGame);

// True once per hold: the rear right button held a second while a game runs.
bool takePauseHold();

// True when a gun button went down in a game since the last call: a press,
// for the screen's dim and time played (App::followGunsInGame). In the menus
// the pushed presses count by themselves (App::handleEvent).
bool takePressInGame();

// True for a press a gun made in the menus.
bool isGun(uint32_t padId);

// WHERE THE AIM LANDS ON THE GAME'S PICTURE. `x`, `y` are the gun's aim as a
// share of the screen (Gun::x, Gun::y); the picture is the rectangle it is
// drawn in, as a share of the same screen. The answer is
// libretro's, -32767 at the picture's left or top edge to 32767 at its right
// or bottom; false when the aim is off the picture, which is where a game's
// reload by shooting off the screen is (the bars beside a 4:3 picture are
// still inside the border, so the gun sees them).
bool onPicture(float x, float y, float picX, float picY, float picW, float picH, int16_t* outX,
               int16_t* outY);

// HOW AN EMULATOR TAKES A GUN (#575), read from each core's source at our pin.
// One of two ways, and nothing for a core the console hands no gun yet:
struct Takes {
    // THE CONSOLE PUTS THE GUN IN: in a light-gun game a list names (the
    // arcade lists, Batocera's list of home gun games in lightgun_games.h,
    // listedGunGame), each gun plugged in goes in as this device, into its
    // player's port, gun 1 in port 1 and gun 2 in port 2, or where whoever
    // started the game puts it (orderByStarter, portsFor; Core::setGuns).
    // FinalBurn Neo, Beetle Saturn, Flycast, Opera; Genesis Plus GX on a
    // Master System, whose Light Phaser the core never picks itself.
    unsigned device = 0;
    // WHOEVER STARTS THE GAME DECIDES WHERE THE GUNS GO (portsFor): started
    // by a gun's press on Play (LaunchJob::startedByGun), the guns go first,
    // gun 1 in port 1 and gun 2 in port 2, and every controller in the ports
    // after them; started any other way, every controller keeps the port it
    // has with no gun and the guns go after them. A gun never takes a
    // controller's port. Opera, whose 3DO reads its chain of controllers in
    // port order.
    bool orderByStarter = false;
    // THE CORE PUTS THE GUN IN, per game, from what it knows of the game:
    // these ports, one bit each, are left to it, told `autoDevice`, its own
    // "choose for this game", or nothing at all where it chose as the game
    // loaded (0). Each gun answers on a port the core reads a light gun from,
    // gun 1 on the first (core_input.cpp). FCEUmm; Genesis Plus GX on a
    // Genesis or Sega CD.
    unsigned corePorts = 0;
    unsigned autoDevice = 0;
    // THE PAD BESIDE GUN 1 (#575 rule 4): the port of the pad a gun game of
    // this system reads beside the gun, which gun 1 also presses
    // (padPresses), and player 1's own pad when it is not player 1's port.
    // A gun game the console puts the gun in for has a pad there always. -1
    // where gun 1 is in player 1's own port (FinalBurn Neo).
    int padPort = -1;
    // A GUN WITH ONLY A TRIGGER (the Zapper, the Light Phaser): its second and
    // third buttons are the pad's B and A, not the gun's.
    bool triggerOnly = false;
};

// `platformSlug` is RomM's slug, `gunPlugged` whether a gun is plugged in as
// the game starts: Genesis Plus GX's own gun takes player 2's pad port, so on
// a Genesis or Sega CD the console leaves that port to the core only then.
Takes takes(const std::string& core, const std::string& platformSlug, bool gunPlugged);

// WHERE THE CONTROLLERS AND THE GUNS GO as a game loads, where the console
// puts the guns in, counted from 0: player p's controller into port
// firstPad + p, gun n into port firstGun + n. Both 0, each gun in its
// player's own port, unless the emulator's order follows whoever started
// the game (Takes::orderByStarter, `orderByStarter` here): then, started by
// a gun's press with a gun plugged in, the guns first and the controllers
// after them; started any other way, or with no gun plugged in, the
// controllers where they are with no gun and the guns after them. `pads` is
// how many controller ports the game loads with, `gunsPlugged` the guns
// plugged in as it loads, one bit each.
struct Ports {
    int firstPad = 0;
    int firstGun = 0;
};
Ports portsFor(bool orderByStarter, bool startedByGun, int pads, unsigned gunsPlugged);

// A HOME GAME THAT TAKES A GUN BY THE CONSOLE'S OWN LIST, for a system whose
// core never picks its gun itself: a Master System game the Light Phaser
// plays, by the CRC32 of its ROM, `romPath` (phaserGame). False for any
// other platform, a file that cannot be read, and every other game.
bool listedGunGame(const std::string& platformSlug, const std::string& romPath);
bool phaserGame(uint32_t crc);

// A LIGHT-GUN GAME'S OWN CORE OPTIONS (#575), laid over the core's others
// as the game loads (launch.cpp): none for any other game, and none for most
// cores. Beetle Saturn's whole picture, where its aim lands right.
std::map<std::string, std::string> coreOptions(const std::string& core, bool gunGame);

// WHICH OF GUN 1'S BUTTONS PRESS THE PAD BESIDE IT (#575 rule 4), as the
// RetroPad's buttons, one bit per id: Start, the coin as Select and the
// D-pad; on a gun with only a trigger also the second button as B and the
// third as A.
uint32_t padPresses(uint16_t buttons, bool triggerOnly);

// The share of the screen's height the border takes on each side (#575 rule
// 9): white, 2%.
constexpr float kBorderShare = 0.02f;

// --light-gun-test: the rules here with no gun and no screen.
int test();

}  // namespace lightgun
