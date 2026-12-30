// `--top-rated-test` (#905, toprated.h): which games Home's Top rated rows
// pick from a stand-in RomM (romm_standin.h), and what those rows do as games
// are played, favorites come and go, a system is hidden, the person changes
// and RomM goes away. Asks no real server and opens no screen.

#include "toprated.h"

#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "app.h"

#include "arcadematch.h"
#include "catalog.h"
#include "fileio.h"
#include "library.h"
#include "playtime.h"
#include "romm_standin.h"
#include "storage.h"
#include "wii.h"

namespace toprated {
namespace {

using rommstandin::Rom;
using rommstandin::StandIn;

int failed = 0;
void check(bool ok, const std::string& what) {
    std::fprintf(stderr, "[top rated] %s: %s\n", ok ? "ok" : "FAILED", what.c_str());
    failed += !ok;
}

std::vector<int> idsOf(const std::vector<romm::Game>& games) {
    std::vector<int> out;
    for (const romm::Game& g : games) out.push_back(g.id);
    return out;
}
// The games of a row, by RomM's ids.
std::vector<int> on(const Library& lib, const std::vector<int>& row) {
    std::vector<int> out;
    for (const int i : row) out.push_back(lib.games[static_cast<size_t>(i)].id);
    return out;
}
std::vector<int> first(const std::vector<int>& ids, size_t from, size_t to) {
    return {ids.begin() + static_cast<std::ptrdiff_t>(std::min(from, ids.size())),
            ids.begin() + static_cast<std::ptrdiff_t>(std::min(to, ids.size()))};
}
std::vector<int> without(std::vector<int> ids, int id) {
    std::erase(ids, id);
    return ids;
}

// The stand-in's games are numbered by their system: 1xx NES, 2xx SNES, 3xx
// Genesis, 4xx arcade, 5xx a system not played here, 6xx Wii; and 700 is NES
// as well, from a second folder of it.
int systemOf(int id) { return id == 700 ? 1 : id / 100; }

}  // namespace

int test() {
    failed = 0;
    char root[] = "/tmp/cabinetos-toprated-XXXXXX";
    if (!mkdtemp(root)) return 1;
    setenv("HOME", (std::string(root) + "/home").c_str(), 1);
    setenv("CABINETOS_DRIVES", (std::string(root) + "/drives").c_str(), 1);
    storage::setRoot(root);
    std::string err;
    if (!storage::ensureTree(&err)) {
        std::fprintf(stderr, "[top rated] scratch root unusable: %s\n", err.c_str());
        return 1;
    }
    const std::string coreDir = std::string(root) + "/cores";
    storage::makeDirs(coreDir);
    catalog::setCoreDirectory(coreDir.c_str());
    for (const char* slug : {"nes", "snes", "genesis", "wii"}) {
        romm::Platform p;
        p.slug = slug;
        if (const catalog::Coverage c = catalog::coverageFor(p); c.core)
            cab::writeBytes(coreDir + "/" + catalog::coreFileName(c.core), std::string("core"));
    }
    cab::writeBytes(coreDir + "/" + catalog::coreFileName("fbneo_libretro"), std::string("core"));
    cab::writeBytes(coreDir + "/fbneo_libretro.catalogue",
                    std::string("# fbneo\nopwolf w g 0000000a:10\nsf2 w - 00000001:100\n"));
    arcadematch::setDirectory(coreDir);

    // THE SERVER: three systems with 30 good games each, of which every third
    // is well known, by its votes or by its critics, and 20 that are not good;
    // the arcade with a good light-gun game and one more; a system not played;
    // a second folder of NES with one more; and the Wii with two good games,
    // both only for a Wii Remote, which is read off a game's own code.
    StandIn romm;
    romm.systems = {{1, "nes", "NES"},
                    {2, "snes", "SNES"},
                    {3, "genesis", "Genesis"},
                    {4, "arcade", "Arcade"},
                    {5, "jaguar", "Jaguar"},
                    {6, "wii", "Wii"},
                    {7, "nes", "NES too"}};
    auto rate = [&](int id, int system, const std::string& name, int rating, int votes, int critics) {
        Rom r{id, system, name, false, ""};
        r.rating = rating;
        r.votes = votes;
        r.critics = critics;
        romm.roms.push_back(r);
    };
    for (int s = 1; s <= 3; ++s)
        for (int i = 0; i < 50; ++i)
            rate(s * 100 + i, s, "Game " + std::to_string(s * 100 + i), i < 30 ? 80 + i % 20 : 79,
                 i % 6 == 0 ? kKnownVotes : 1, i % 6 == 3 ? static_cast<int>(kKnownCritics) : 0);
    rate(400, 4, "opwolf", 95, 500, 90);
    rate(401, 4, "sf2", 95, 500, 90);
    rate(500, 5, "Jaguar", 95, 500, 90);
    rate(700, 7, "Another folder's", 95, 500, 90);
    for (const int id : {600, 601}) {
        rate(id, 6, "Remote " + std::to_string(id), 95, 500, 90);
        wii::rememberCode(id, "RSPE");
    }
    const std::vector<Rom> every = romm.roms;
    if (!romm.open()) {
        check(false, "a stand-in RomM on loopback");
        return 1;
    }
    storage::User me;
    me.id = 7;
    me.name = "me";
    storage::makeDirs(storage::userDir(me));
    const std::string address = "http://127.0.0.1:" + std::to_string(romm.port);
    romm::Client client;
    if (!client.setAddress(address, &err)) {
        check(false, "the client reaches the stand-in: " + err);
        romm.close();
        return 1;
    }
    client.useToken("rmm_test");
    Library whole = loadLibrary(client, me);
    check(romm.ratedAsked == 0, "reading a library asks for no ratings");
    auto picked = [&](unsigned dice, const hiddensystems::List& hidden = {}) {
        std::vector<romm::Game> out;
        std::string why;
        check(pick(client, whole.platforms, hidden, std::mt19937(dice), &out, &why), "picked " + why);
        return out;
    };

    // ---- The pick ----------------------------------------------------------
    {
        const std::vector<romm::Game> got = picked(1);
        const std::vector<int> ids = idsOf(got);
        check(romm.ratedAsked == 1 && romm.knownAsked == 1, "in two requests");
        check(ids.size() > 2 * kRecentGames && std::set<int>(ids.begin(), ids.end()).size() == ids.size(),
              "enough for both rows, none twice");
        check(std::all_of(ids.begin(), ids.end(), [](int id) { return id % 100 < 30; }),
              "only what RomM rates 80 or more");
        check(!std::count(ids.begin(), ids.end(), 500), "none on a system not played here");
        check(!std::count(ids.begin(), ids.end(), 400) && std::count(ids.begin(), ids.end(), 401),
              "none that needs a light gun, and the one beside it");
        check(std::none_of(ids.begin(), ids.end(), [](int id) { return systemOf(id) == 6; }),
              "nor a Wii Remote");
        std::set<int> one, two;
        for (const int id : first(ids, 0, 4)) one.insert(systemOf(id));
        for (const int id : first(ids, 4, 7)) two.insert(systemOf(id));
        check(one == std::set<int>{1, 2, 3, 4},
              "one of each system first, a system in two folders once");
        check(two == std::set<int>{1, 2, 3}, "then round again, without the one that has no more");
        const std::vector<int> start = first(ids, 0, 4);
        check(std::all_of(start.begin(), start.end(),
                          [](int id) { return systemOf(id) == 4 || id % 100 % 3 == 0; }),
              "a well-known one before the others, by its votes or its critics");
        check(idsOf(picked(1)) == ids && idsOf(picked(2)) != ids, "at random, another each time");
    }
    {
        // No well-known one on a system: any of them.
        for (Rom& r : romm.roms) r.votes = r.critics = 0;
        check(picked(3).size() > 2 * kRecentGames, "with none well known, any good one");
        romm.roms = every;
        // Two copies of one game.
        for (Rom& r : romm.roms)
            if (r.system == 1 || r.system == 7) r.name = "Same";
        const std::vector<int> ids = idsOf(picked(4));
        check(std::count_if(ids.begin(), ids.end(), [](int id) { return systemOf(id) == 1; }) == 1,
              "one of the copies of a game on a system");
        romm.roms = every;
    }
    {
        // More good games than RomM sends at once: the last systems are asked
        // for by themselves.
        romm.mostAtOnce = 35;
        romm.ratedAsked = 0;
        const std::vector<int> ids = idsOf(picked(5));
        std::set<int> systems;
        for (const int id : ids) systems.insert(systemOf(id));
        check(systems.count(1) && systems.count(2) && systems.count(3) && romm.ratedAsked > 1,
              "a library with more than one answer holds starves no system of it");
        romm.mostAtOnce = 1000;
    }

    // ---- Home's rows, from a pick in hand ------------------------------------
    {
        Library lib = whole;
        lib.topRatedAll = picked(6);
        const std::vector<int> all = idsOf(lib.topRatedAll);
        check(showPlayable(lib) && on(lib, lib.topRated[0]) == first(all, 0, 16) &&
                  on(lib, lib.topRated[1]) == first(all, 16, 32) && full(lib),
              "nothing played, no favorite: two rows of sixteen, in the pick's order");
        check(!showPlayable(lib), "and nothing changes while nothing did");
        const std::vector<int> below = on(lib, lib.topRated[1]);

        // One on the second row is played.
        const int card = lib.topRated[1][3];
        lib.recentAll = {card};
        check(showPlayable(lib) && lib.shelf == std::vector<int>{card} && lib.topRated[0].empty(),
              "a game played: Recent has the first row's place");
        check(first(on(lib, lib.topRated[1]), 0, 15) == without(below, below[3]) &&
                  lib.topRated[1].size() == 16,
              "the second keeps its games, but the one on Recent, and is full");
        lib.favoritesAll = {lib.topRated[1][0]};
        check(showPlayable(lib) && lib.topRated[0].empty() && lib.topRated[1].empty() && !missing(lib),
              "one favorite as well: no Top rated");
        lib.favoritesAll.clear();
        showPlayable(lib);
        check(first(on(lib, lib.topRated[1]), 0, 15) == without(below, below[3]),
              "and without it the same games are back");

        // Hidden, and shown again.
        lib.recentAll.clear();
        showPlayable(lib);
        hiddensystems::hide(lib, {{"nes", "NES"}});
        const std::vector<int> up = on(lib, lib.topRated[0]), down = on(lib, lib.topRated[1]);
        check(up.size() == 16 && !down.empty() &&
                  std::none_of(up.begin(), up.end(), [](int id) { return systemOf(id) == 1; }) &&
                  std::none_of(down.begin(), down.end(), [](int id) { return systemOf(id) == 1; }),
              "a system hidden: none of its games, at once");
        hiddensystems::hide(lib, {});
        check(on(lib, lib.topRated[0]) == first(all, 0, 16) &&
                  on(lib, lib.topRated[1]) == first(all, 16, 32),
              "and shown again, they are back where they were");
    }
    {
        // Fewer than a row's.
        Library lib = whole;
        std::vector<romm::Game> few = picked(7);
        std::vector<romm::Game> more(few.begin() + 10, few.end());
        few.resize(10);
        lib.topRatedAll = few;
        showPlayable(lib);
        check(lib.topRated[0].size() == 10 && lib.topRated[1].empty() && !full(lib),
              "ten good games: one row, with places left");
        add(&lib.topRatedAll, few);
        check(lib.topRatedAll.size() == 10, "the same ones again add nothing");
        add(&lib.topRatedAll, more);
        showPlayable(lib);
        check(first(on(lib, lib.topRated[0]), 0, 10) == idsOf(few) && full(lib),
              "topped up after the ones there");
        lib.topRatedAll.clear();
        showPlayable(lib);
        check(lib.topRated[0].empty() && lib.topRated[1].empty(), "with no pick, no rows");
    }

    // ---- The App ------------------------------------------------------------
    // What it does each frame, on the Library page, where a change may come at
    // once. No screen is open: its covers are never drawn.
    storage::setCurrentUser(me);
    auto app = std::make_unique<App>();
    app->rommAddress = address.c_str();
    app->liveClient.setAddress(address, &err);
    app->liveClient.useToken("rmm_test");
    check(app->liveClient.haveToken(), "signed in to the stand-in");
    app->stack = {App::Screen::Home, App::Screen::Library};
    auto start = [&] {
        app->lib = loadLibrary(app->liveClient, me);
        app->libFromDrive = false;
        app->libraryLoaded();
        app->homeFromTheStart();
    };
    // Until its answer is on Home, or five seconds.
    auto wait = [&] {
        for (int i = 0; i < 500; ++i) {
            app->followTopRated();
            if (!app->topRatedAsk.out && !app->topRatedAsk.held) return;
            ::usleep(10000);
        }
    };
    Library& lib = app->lib;
    romm.ratedAsked = 0;
    start();
    check(app->homeEmpty() && app->topRatedComing(), "a new person: Home waits for the pick");
    wait();
    check(romm.ratedAsked == 1 && !app->topRatedComing() && app->focusRow == App::RowTopRated &&
              app->focusSlot == 0 && full(lib),
          "asked once, both rows, and the highlight on the first game");
    const std::vector<int> one = on(lib, lib.topRated[0]);
    app->followTopRated();
    check(romm.ratedAsked == 1 && on(lib, lib.topRated[0]) == one, "and not again");
    check(app->rowAfter(App::RowTopRated, +1) == App::RowTopRatedMore && app->homeTopRow() == App::RowTopRated,
          "down goes to the second row");

    // The heart pressed on a game's page.
    auto heart = [&](int card) {
        screens::GameDetail d;
        d.cardIndex = card;
        d.favorite = std::count(lib.favorites.begin(), lib.favorites.end(), card) > 0;
        app->detailScreen.open(d);
        screens::Result res;
        res.value = lib.games[static_cast<size_t>(card)].id;
        app->toggleFavorite(res);
    };
    app->focusRow = App::RowTopRated;
    app->focusSlot = 5;
    const int loved = lib.topRated[0][5];
    const std::vector<int> second = on(lib, lib.topRated[1]);
    heart(loved);
    check(lib.favorites == std::vector<int>{loved} && lib.topRated[0].empty() &&
              on(lib, lib.topRated[1]) == second && app->focusRow == App::RowFavorites &&
              app->focusSlot == 0,
          "the first favorite has the first row's place, the second stays, the highlight goes to it");
    showPlayable(lib);
    check(lib.favorites == std::vector<int>{loved}, "and is still there as a controller comes or goes");
    app->playedJustNow(lib.games[static_cast<size_t>(lib.topRated[1][2])].id, playtime::Session{});
    check(lib.shelf.size() == 1 && lib.topRated[1].empty() && app->cardAt(app->focusRow, app->focusSlot),
          "the first game played as well: Recent and Favorites, and the highlight on a cover");
    heart(loved);
    check(lib.favorites.empty() && lib.topRated[1].size() == 16 &&
              !std::count(lib.topRated[1].begin(), lib.topRated[1].end(), lib.shelf[0]) &&
              app->rowAfter(App::RowRecent, +1) == App::RowTopRatedMore && romm.ratedAsked == 1,
          "the last favorite off: Top rated is back under Recent, without the game on it, and "
          "without asking");

    // Another start is another pick.
    start();
    check(lib.topRated[0].empty(), "started again, the old pick is gone");
    wait();
    check(romm.ratedAsked == 2 && full(lib) && on(lib, lib.topRated[0]) != one, "and there is a new one");
    const std::vector<int> two = on(lib, lib.topRated[0]);
    app->newTopRated();
    wait();
    check(on(lib, lib.topRated[0]) != two && romm.ratedAsked == 3, "as when Guest is picked again");

    // Somebody with both rows.
    for (Rom& r : romm.roms) {
        r.favorite = r.id == 101;
        if (r.id == 102) r.played = "2026-12-01T10:00:00+00:00";
    }
    start();
    wait();
    check(romm.ratedAsked == 3 && !app->topRatedAsk.asked && lib.topRatedAll.empty(),
          "somebody with Recent and Favorites: RomM is never asked");
    romm.roms = every;

    // No ratings.
    for (Rom& r : romm.roms) r.rating = 0;
    start();
    wait();
    check(app->homeEmpty() && !app->topRatedComing() && !app->topRatedAsk.held,
          "a library with no ratings: Home as it is today, and it says so");
    app->topRatedAsk.asked = false;   // as Home asks RomM again (startLibraryRead)
    app->followTopRated();
    check(app->topRatedAsk.out && !app->topRatedComing(), "which does not go away while it asks again");
    wait();
    romm.roms = every;

    // RomM fails, and is asked again.
    romm.ratedFail = true;
    start();
    wait();
    check(app->homeEmpty() && !app->topRatedComing(), "RomM does not answer: Home as it is today");
    romm.ratedFail = false;
    app->topRatedAsk.asked = false;
    wait();
    check(full(lib), "and Top rated is there once it does");

    // Away.
    app->lib = offlineLibrary();
    app->libFromDrive = true;
    app->homeFromTheStart();
    const int askedBefore = romm.ratedAsked;
    wait();
    check(app->homeEmpty() && !app->topRatedComing() && lib.topRatedAll.empty() &&
              romm.ratedAsked == askedBefore,
          "no server: no Top rated, nothing asked, Home as it is today");

    // A pick for somebody who has gone.
    start();
    app->followTopRated();
    storage::User her;
    her.id = 8;
    her.name = "her";
    storage::makeDirs(storage::userDir(her));
    storage::setCurrentUser(her);
    app->newTopRated();
    check(app->topRatedAsk.dropped, "one out as the person changes is dropped");
    wait();
    wait();
    check(app->topRatedAsk.forUser == her.id && full(lib), "and the new person has their own");

    app.reset();
    romm.close();
    storage::removeEntry(root);
    std::fprintf(stderr, "[top rated] %s\n", failed ? "FAILED" : "all passed");
    return failed ? 1 : 0;
}

}  // namespace toprated
