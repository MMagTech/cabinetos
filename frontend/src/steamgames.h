// The games installed in Steam, as a platform of the console's own in the
// Library (#908): the list the session writes as Steam ends
// (/usr/libexec/cabinetos-steam-games), their tile and their cards, and when
// each was last played. docs/SETTINGS.md, Steam;
// docs/decisions/2026-12-30-steam-games-for-the-owner.md. The slice Steam
// lives in and the handover to it are steam.h's.
//
// A CARD LIKE ANY OTHER, FOR A GAME RomM HAS NEVER HEARD OF. Home, Search, the
// grid and a game's page hold cards and RomM's entries for them, so a Steam
// game has both, made here. ITS ID IS STEAM'S NUMBER BELOW ZERO: RomM's ids
// are above it, so the two never meet, and a game's id alone says which it is
// (owns). Nothing about one is ever asked of RomM or sent to it.
//
// ONLY THE CONSOLE'S OWNER HAS IT, never Guest, and only while Steam is set
// up and not hidden. With no game installed there is no tile.

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "romm_types.h"
#include "users.h"

struct Library;

namespace steamgames {

// What the platform is called to everything that asks a game's system
// (hiddensystems::hides, catalog::coverageFor). RomM's slugs have no colon.
constexpr const char* kSlug = "cabinetos:steam";
// Its tile's query, which is asked of nobody.
constexpr const char* kQuery = "steam";
// Steam's covers are 600x900.
constexpr float kCoverShape = 2.0f / 3.0f;

// Whether a card's id is a Steam game's, and Steam's own number for it.
constexpr bool owns(int id) { return id < 0; }
constexpr int numberOf(int id) { return -id; }

struct Game {
    int number = 0;
    std::string name;
    int64_t bytes = 0;
    std::string library;   // the folder it is in on another drive; empty in Steam's own
};

// The list as it is on the drive, a game on a drive that is out among them.
// One with no name, or a number that is not one, is left out.
std::vector<Game> list();
// Whether its drive is in.
bool here(const Game& g);
// The entry a card is made from: its name, size and covers, those that are
// here now.
romm::Game entry(const Game& g);

// What a game's page shows of it, from Steam's store: empty until it is here.
struct Page {
    std::string year, maker, players;
    std::vector<std::string> shots;   // its screenshots, three at most
};
Page page(int id);

// Whether `who` is somebody who may see them, and whether they show now.
bool forPerson(const storage::User& who);
bool shown(const storage::User& who);
// Whether one is here to play, whoever is on the console: with it, a start
// that finds no server goes on without one (serverwait.cpp).
bool anyHere();

// INTO A LIBRARY AS IT IS MADE (loadLibrary, offlineLibrary), before Home's
// rows are: a card for each game on the list, when each was played
// (Library::playedHere), and the tile. Nothing for anybody but the owner.
void load(Library& lib, const storage::User& who);
// Which of them show now, `lib.steam`, and the tile with them. True when that
// or a cover changed. A game whose drive is out keeps its card, so its heart
// and its place on Recent are there when the drive is.
bool arrange(Library& lib, const storage::User& who);
// The tile, from `lib.steam`: none with no game (arrangePlatformTiles).
void putTile(Library& lib);
// Whether one of its cards shows now.
bool shows(const Library& lib, int id);
// What arrange would read, in one number: the list, the covers, the drives,
// and whether they show at all. Cheap enough to ask once a second.
uint64_t sign(const storage::User& who);

// Whether a game can be started now: on the list, its drive in, and shown to
// this person.
bool canStart(int id, const storage::User& who);
// When each was last played, by its card's id: kept in the owner's folder,
// with what the session noted since (steam-games/played) taken in.
std::map<int, int64_t> played(const storage::User& who);

// Those with `query` in their name, whatever the capitals, in the tile's
// order: what Search puts beside RomM's answer. None while Steam is hidden as
// a system.
std::vector<int> matching(const Library& lib, const std::string& query);

// Steam was removed: its games' list and covers go too.
void forget();

// `--steam-games-test`, steamgames_test.cpp. 0 when all pass.
int test();

}  // namespace steamgames
