// Which home games take a light gun, and which gun (#575): Batocera's list,
// /usr/share/cabinetos/light-gun-games.txt, made from its gamesdb.xml at a
// pin by tools/light-gun-games.py. A home system's emulator mostly keeps no
// such list (PCSX ReARMed and Snes9x at our pins have none), so a game on
// this one gets its system's gun on the port its core takes it in
// (lightgun::takes), and a game not on it is played as it always was. The list says a game takes a
// gun, not that it needs one: no home game is greyed by it (#575 rule 8).
// Arcade games are not here: each emulator's own list says which of its sets
// are gun games (arcadematch.h).
//
// A GAME IS FOUND BY ITS NAME, as Batocera finds it (its MameNames::isLightgun
// at the list's pin): RomM's name for the game and its file's name, each in
// lower-case letters and digits with anything in brackets left out, equal to
// a game's id in the list or holding one, the longest that fits. "Time Crisis:
// Project Titan (USA)" is "timecrisisprojecttitan".

#pragma once

#include "lightgun.h"

#include <string>

namespace lightgungames {

// The gun the game takes on its core, by the list for the core's system, and
// what else the list says of it; Kind::None for a game not on it, and for
// every game of a core with no list. `title` is RomM's name for the game,
// `fileStem` its file's name without its ending. Read on first use, from
// whichever thread asks first.
lightgun::GunGame find(const std::string& core, const std::string& title,
                       const std::string& fileStem);

// A name as the list's ids are written: lower-case letters and digits, with
// anything in round or square brackets left out.
std::string indexed(const std::string& name);

// Run by --light-gun-test: finding games by their names in a list written in
// the test, and in the shipped list where the test runs from frontend/.
int test();

}  // namespace lightgungames
