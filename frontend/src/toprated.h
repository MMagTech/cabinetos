// Top rated (#905): good games from the library where Home has no Recent or no
// Favorites, so a new person's Home is not empty. Which games, in what order,
// and which of them Home's rows show. When RomM is asked is the App's side, in
// toprated.cpp.
//
// ONE GAME FROM EACH SYSTEM, picked at random among those RomM rates 80 or
// more, a well-known one first; then round the systems again. Only games that
// play whatever is plugged in. Never a hidden system's, nor one that is already
// on Home's other row. A library with no such game has no such row.
//
// THE PICK IS MADE ONCE and kept in its order (Library::topRatedAll): at each
// start, each switch of person and each time Guest is picked. What changes on
// Home afterwards only takes a game out of a row or lets the next one in, so
// nothing is reshuffled under anybody. Nothing of it is kept on the drive, so
// there is none with no server.
// docs/decisions/2026-12-30-top-rated-fills-an-empty-row.md

#pragma once

#include <random>
#include <string>
#include <vector>

#include "hiddensystems.h"
#include "romm_types.h"

namespace romm {
class Client;
}
struct Library;

namespace toprated {

// What RomM's average rating, of 100, makes a good game.
constexpr int kGoodRating = 80;
// And what makes one well known: this many votes on IGDB, or this from its
// critics.
constexpr int kKnownVotes = 10;
constexpr double kKnownCritics = 70.0;
// How many of a system's are looked at for a well-known one, at least.
constexpr size_t kOfASystem = 3;
// How long the start-up screen, or the curtain of a switch, waits for the pick
// when Home would have nothing else on it.
constexpr unsigned kWaitMs = 3000;
// A row coming, going or taking another's place on Home.
constexpr float kFade = 0.300f;

// The pick, asked of RomM in two requests (Client::fetchWellRated,
// fetchHowKnown), more for a library with over a thousand good games. `out`
// empty, and true, for a library with no good game in it.
// Touches nothing else, so it may run on a worker.
bool pick(romm::Client& client, const std::vector<romm::Platform>& platforms,
          const hiddensystems::List& hidden, std::mt19937 dice, std::vector<romm::Game>* out,
          std::string* err);
// More of it, after what is there: what is on Home stays where it is.
void add(std::vector<romm::Game>* all, std::vector<romm::Game> more);

// Whether Home has a place for it: no Recent or no Favorites.
bool missing(const Library& lib);
// Whether every place it has is taken.
bool full(const Library& lib);
// The games its two rows show of a pick, as Home is now.
struct Rows {
    std::vector<const romm::Game*> row[2];
};
Rows rowsOf(const Library& lib, const std::vector<romm::Game>& all);
// Library::topRated from the pick in hand. True when a row changed.
bool lay(Library& lib);

// `--top-rated-test`, toprated_test.cpp. 0 when all pass.
int test();

}  // namespace toprated
