// WHICH HOME GAMES TAKE A LIGHT GUN (#575): Batocera's list, read from
// /usr/share/cabinetos/light-gun-games.txt (tools/light-gun-games.py made it
// from Batocera's gamesdb.xml at a pinned commit; frontend/data holds it). In
// a game it names, the launch puts each gun into its player's port
// (LaunchJob::lightGunGame, lightgun::deviceFor). An arcade game's gun comes
// from the arcade lists instead (arcadematch.h).
//
// THE LIST SAYS A GAME TAKES A GUN, NOT THAT IT NEEDS ONE (#575 rule 8): a
// home game it names is never greyed, plays with pads as before while no gun
// is plugged in, and takes the gun in place of player 1's pad once one is.
//
// ONE RULE FOR EVERY GAME, BATOCERA'S OWN (MameNames.cpp, isLightgun, in
// batocera-emulationstation): a name is read as its letters and digits,
// lower case, leaving out whatever is in brackets, so "Virtua Cop 2 (USA)"
// is "virtuacop2" and "House of the Dead, The (USA)" is "houseofthedeadthe";
// a game takes a gun when that holds one of its system's ids, as the whole or
// a part. Both RomM's name for the game and its file's name are read, since
// either can be in another language or carry an article at its end (RomM
// names Death Crimson in Japanese; its file is "Death Crimson (Japan).chd").
// One difference: Batocera keeps a digit in brackets ("(Disc 2)"), by a slip
// in its test; this does not.

#pragma once

#include <string>

namespace lightgun {

// Whether the home game on RomM platform `slug` (catalog's key), named
// `name` by RomM and stored as `fsName`, takes a light gun. False for a
// platform the list has no games for. Cheap after the first call, from any
// thread: the list is read once.
bool homeGame(const std::string& slug, const std::string& name, const std::string& fsName);

// A name as the list's ids are written (above).
std::string listName(const std::string& name);

// --light-gun-test's part for the list: its rule, with no file.
int gamesTest();

}  // namespace lightgun
