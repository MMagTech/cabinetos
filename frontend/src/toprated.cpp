// Home's Top rated rows (toprated.h, #905): the pick, asked of RomM; which of
// it Home's rows show; and the App's side, which asks for it where a row is
// missing and puts the answer on Home. --top-rated-test is in
// toprated_test.cpp.

#include "toprated.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <utility>

#include "app.h"

#include "catalog.h"
#include "covertiles.h"
#include "library.h"
#include "romm.h"
#include "storage.h"

namespace toprated {

// Both rows, and as many again as Recent can take out of them.
constexpr size_t kEnough = 3 * kRecentGames;
// How many of a system's more are asked for where some may need something
// plugged in, which is read off the game's own file on the server and so is
// known only once that is done (Client::fillCode).
constexpr size_t kInCase = 3;
// The most ids RomM takes in one request.
constexpr size_t kMostIds = 500;

static bool readOffItsFile(const std::string& slug) {
    return slug == "wii" || slug == "ngc" || slug == "wiiu" || slug == "xbox360";
}

// Every good game on a system played here, by its system: RomM's slug for it,
// so one kept in ten folders, as an arcade is, counts once. A library with more
// than RomM sends at once is asked for again by name of the systems nothing
// came of, so none is left out for coming late in the alphabet.
static bool wellRated(romm::Client& client, const std::vector<romm::Platform>& platforms,
                      std::map<std::string, std::vector<romm::Game>>* bySystem,
                      std::string* err) {
    std::set<int> played;
    for (const romm::Platform& p : platforms)
        if (p.romCount > 0 && catalog::playable(p)) played.insert(p.id);
    std::string among;
    for (int asked = 0; asked < 3; ++asked) {
        std::vector<romm::Game> games;
        int total = 0;
        if (!client.fetchWellRated(kGoodRating, among, &games, &total, err)) return asked > 0;
        const bool all = static_cast<int>(games.size()) >= total;
        std::set<int> came;
        for (romm::Game& g : games) {
            came.insert(g.platformId);
            if (played.count(g.platformId) && (readOffItsFile(g.platformSlug) || playsAlways(g)))
                (*bySystem)[g.platformSlug].push_back(std::move(g));
        }
        for (const int id : came) played.erase(id);
        if (all || came.empty() || played.empty()) return true;
        // Those that came are done with; `played` is what is still to look on.
        among = platformsQuery({played.begin(), played.end()});
    }
    return true;
}

bool pick(romm::Client& client, const std::vector<romm::Platform>& platforms,
          const hiddensystems::List& hidden, std::mt19937 dice, std::vector<romm::Game>* out,
          std::string* err) {
    out->clear();
    std::map<std::string, std::vector<romm::Game>> bySystem;
    if (!wellRated(client, platforms, &bySystem, err)) return false;

    // THE SYSTEMS IN AN ORDER OF THEIR OWN, and each one's games in another. A
    // second copy of a game on the same system is left out.
    std::vector<std::vector<romm::Game>> systems;
    for (auto& [slug, games] : bySystem) {
        if (games.empty()) continue;
        std::set<std::string> names;
        std::erase_if(games, [&](const romm::Game& g) { return !names.insert(g.name).second; });
        std::shuffle(games.begin(), games.end(), dice);
        systems.push_back(std::move(games));
    }
    std::shuffle(systems.begin(), systems.end(), dice);

    // Of each, enough to fill the rows with what the systems that show have.
    size_t each = kOfASystem;
    for (size_t before = 0;; ++each) {
        size_t have = 0;
        for (const std::vector<romm::Game>& games : systems)
            if (!hiddensystems::hides(hidden, games.front().platformSlug))
                have += std::min(games.size(), each);
        if (have >= kEnough || have == before) break;
        before = have;
    }
    std::vector<int> ids;
    for (std::vector<romm::Game>& games : systems) {
        const std::string& slug = games.front().platformSlug;
        const size_t want = (hiddensystems::hides(hidden, slug) ? kOfASystem : each) +
                            (readOffItsFile(slug) ? kInCase : 0);
        if (games.size() > want) games.resize(want);
        for (const romm::Game& g : games) ids.push_back(g.id);
    }
    if (ids.size() > kMostIds) ids.resize(kMostIds);
    std::vector<romm::RatedGame> rated;
    if (!client.fetchHowKnown(ids, &rated, err)) return false;
    std::map<int, romm::RatedGame*> byId;
    for (romm::RatedGame& r : rated) byId[r.game.id] = &r;

    for (std::vector<romm::Game>& games : systems) {
        std::vector<romm::Game> known, others;
        for (const romm::Game& g : games) {
            const auto it = byId.find(g.id);
            if (it == byId.end()) continue;
            const romm::RatedGame& r = *it->second;
            const bool well = r.votes >= kKnownVotes || r.critics >= kKnownCritics;
            (well ? known : others).push_back(r.game);
        }
        games = std::move(known);
        games.insert(games.end(), others.begin(), others.end());
    }
    // ONE OF EACH SYSTEM, THEN ROUND THEM AGAIN, until there are enough. A game
    // whose file has to be read is read as its turn comes, and no others: a new
    // console has read none, and somebody is waiting.
    std::vector<size_t> next(systems.size(), 0);
    size_t shown = 0;
    for (bool any = true; any && shown < kEnough;) {
        any = false;
        for (size_t s = 0; s < systems.size() && shown < kEnough; ++s)
            for (bool found = false; !found && next[s] < systems[s].size();) {
                romm::Game& g = systems[s][next[s]++];
                if (readOffItsFile(g.platformSlug)) client.fillCode(&g);
                if (!playsAlways(g)) continue;
                found = any = true;
                shown += !hiddensystems::hides(hidden, g.platformSlug);
                out->push_back(std::move(g));
            }
    }
    return true;
}

void add(std::vector<romm::Game>* all, std::vector<romm::Game> more) {
    std::set<int> had;
    for (const romm::Game& g : *all) had.insert(g.id);
    for (romm::Game& g : more)
        if (had.insert(g.id).second) all->push_back(std::move(g));
}

bool missing(const Library& lib) { return lib.shelf.empty() || lib.favorites.empty(); }

bool full(const Library& lib) {
    const bool both = lib.shelf.empty() && lib.favorites.empty();
    return (!both || lib.topRated[0].size() >= kRecentGames) &&
           lib.topRated[1].size() >= kRecentGames;
}

// THE SECOND ROW KEEPS ITS GAMES as Recent or Favorites takes the first one's
// place: it is filled from its own, then what comes after them, then the first
// row's.
Rows rowsOf(const Library& lib, const std::vector<romm::Game>& all) {
    Rows out;
    if (!missing(lib)) return out;
    std::vector<const romm::Game*> can;
    for (const romm::Game& g : all)
        if (!hiddensystems::hides(lib.hidden, g.platformSlug) && playsAlways(g)) can.push_back(&g);
    const size_t first = std::min(can.size(), kRecentGames);
    if (lib.shelf.empty() && lib.favorites.empty()) {
        out.row[0].assign(can.begin(), can.begin() + static_cast<std::ptrdiff_t>(first));
        for (size_t i = first; i < can.size() && out.row[1].size() < kRecentGames; ++i)
            out.row[1].push_back(can[i]);
        return out;
    }
    std::set<int> there;   // on the row above
    for (const auto* row : {&lib.shelf, &lib.favorites})
        for (const int i : *row)
            if (static_cast<size_t>(i) < lib.games.size())
                there.insert(lib.games[static_cast<size_t>(i)].id);
    std::rotate(can.begin(), can.begin() + static_cast<std::ptrdiff_t>(first), can.end());
    for (const romm::Game* g : can)
        if (out.row[1].size() < kRecentGames && !there.count(g->id)) out.row[1].push_back(g);
    return out;
}

bool lay(Library& lib) {
    const Rows rows = rowsOf(lib, lib.topRatedAll);
    bool changed = false;
    for (int r = 0; r < 2; ++r) {
        std::vector<int> now;
        for (const romm::Game* g : rows.row[r]) {
            // One in hand already says what RomM said of it last.
            const auto it = lib.byRomId.find(g->id);
            now.push_back(it != lib.byRomId.end() ? it->second : appendGame(lib, *g));
        }
        changed = changed || now != lib.topRated[r];
        lib.topRated[r] = std::move(now);
    }
    return changed;
}

}  // namespace toprated

// ---- The App's side ------------------------------------------------------
// Members of the App (app.h).

// How long an answer waits for its covers while Home is showing: in hand, the
// row fades in as pictures. As a read's does (libraryrefresh.cpp).
constexpr double kTopRatedCoverSeconds = 1.5;
// The covers of a row that are on the screen with it scrolled back.
constexpr size_t kCoversInSight = 7;

// Whether the pick is to be asked for: a row is missing, and RomM is there.
// Nobody with both rows ever asks. Behind a switch's curtain only once the
// library is the new person's.
bool App::topRatedWanted() {
    return toprated::missing(lib) && rommAddress && !libFromDrive && !romm::serverAway() &&
           liveClient.haveToken() && storage::currentUser().hasFolder() && !noSystems(lib) &&
           !playing && !standaloneRun.active() && leaving == Leave::None && !poweringDown &&
           (!switchPendingId || switchDone) && !linkupSessionOpen() && !linkupGallery;
}

// Whether the first of this library is on its way, so that an empty Home is
// not yet one with nothing on it. Asking again for a row that is not full takes
// nothing off the screen.
bool App::topRatedComing() {
    const TopRatedAsk& t = topRatedAsk;
    return !t.answered && !romm::serverAway() && ((t.out && !t.dropped) || topRatedWanted());
}

// Whoever it is for, or whatever it was made from, is no more: another pick,
// as a row is missing. Never waits for the one out, which ends by itself
// (App::dropLibraryRead).
void App::newTopRated() {
    TopRatedAsk& t = topRatedAsk;
    if (t.out) t.dropped = t.stop = true;
    t.held.reset();
    t.asked = t.answered = false;
    lib.topRatedAll.clear();
    toprated::lay(lib);
}

// Once a frame: ask where there is something to ask for, and put the answer on
// Home when it may change.
void App::followTopRated() {
    TopRatedAsk& t = topRatedAsk;
    if (t.out && !t.dropped &&
        (playing || standaloneRun.active() || leaving != Leave::None || poweringDown)) {
        t.dropped = t.stop = true;
        t.asked = false;
    }
    std::vector<romm::Game> got;
    std::string err;
    bool ok = false;
    if (t.out && t.job.take(&got, &err, &ok)) {
        t.out = false;
        if (!t.dropped && ok) {
            t.held = std::move(got);
            t.heldAt = power::upSeconds();
        } else if (!t.dropped) {
            t.answered = true;
            // Asked again as Home next asks RomM (startLibraryRead).
            std::fprintf(stderr, "[top rated] not read: %s\n", err.c_str());
        }
        t.dropped = false;
    }
    if (t.held && (t.forUser != storage::currentUser().id || libFromDrive)) t.held.reset();
    if (t.held && topRatedMayCome()) takeTopRated();
    if (!t.asked && !t.out && !t.held && topRatedWanted()) startTopRated();
}

void App::startTopRated() {
    TopRatedAsk& t = topRatedAsk;
    t.forUser = storage::currentUser().id;
    t.asked = t.out = true;
    t.dropped = t.stop = false;
    auto client = std::make_shared<romm::Client>();
    client->copySignIn(liveClient);
    client->stopWhen(&t.stop);
    t.job.start([client, platforms = lib.platforms, hidden = lib.hidden](
                    std::vector<romm::Game>& out, std::string& why) {
        return toprated::pick(*client, platforms, hidden, std::mt19937(std::random_device{}()),
                              &out, &why);
    });
}

// Whether nobody is looking at Home: behind the start-up screen, a switch's
// curtain or Who's playing?, or on another screen.
bool App::homeUnseen() {
    return here() != Screen::Home || (arriving && !arriveLifting) || whoScreen.isOpen() ||
           (switchPendingId && curtain.value() >= 0.995f);
}

bool App::topRatedMayCome() {
    if (playing || standaloneRun.active()) return false;
    if (homeUnseen()) return true;
    if (!libraryMayChange()) return false;
    std::vector<romm::Game> all = lib.topRatedAll;
    toprated::add(&all, *topRatedAsk.held);
    bool in = true;
    for (const auto& row : toprated::rowsOf(lib, all).row)
        for (size_t i = 0; i < std::min(row.size(), kCoversInSight); ++i) {
            if (row[i]->coverPath.empty()) continue;
            const ui::Image& img =
                images.get(covertiles::tileFor(row[i]->coverPath, row[i]->coverLargePath));
            in = in && (img.ready || img.failed);
        }
    return in || power::upSeconds() - topRatedAsk.heldAt >= kTopRatedCoverSeconds;
}

void App::takeTopRated() {
    const libraryrefresh::Rows was = homeRows();
    toprated::add(&lib.topRatedAll, std::move(*topRatedAsk.held));
    topRatedAsk.held.reset();
    topRatedAsk.answered = true;
    if (toprated::lay(lib)) {
        if (homeUnseen()) keepHomeFocus(was);
        else keepHomePlace(was);
    }
    std::fprintf(stderr, "[top rated] %zu game(s) picked, %zu and %zu on Home\n",
                 lib.topRatedAll.size(), lib.topRated[0].size(), lib.topRated[1].size());
}
