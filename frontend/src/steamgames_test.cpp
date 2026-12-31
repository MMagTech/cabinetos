// `--steam-games-test` (#908, steamgames.h): the games installed in Steam in
// the Library, from a list like the one /usr/libexec/cabinetos-steam-games
// writes, against a stand-in RomM on loopback (romm_standin.h) and no other
// network, and with no screen. Who has them, a drive out, Steam hidden and
// removed, hearts and Recent beside RomM's, a refresh, the library off the
// drive, Search, what starts one, that RomM is never asked about one, and
// where the covers of a row are when one is narrower.

#include "steamgames.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "accounts.h"
#include "catalog.h"
#include "detailscreen.h"
#include "favorites.h"
#include "fileio.h"
#include "glide.h"
#include "guest.h"
#include "library.h"
#include "libraryrefresh.h"
#include "romm.h"
#include "romm_standin.h"
#include "rowplaces.h"
#include "steam.h"
#include "storage.h"

namespace steamgames {
namespace {

using namespace rommstandin;   // NOLINT: the stand-in RomM's names

std::string titles(const Library& lib, const std::vector<int>& row) {
    std::string out;
    for (const int i : row) out += (out.empty() ? "" : ",") + lib.cards[static_cast<size_t>(i)].title;
    return out;
}

std::string tiles(const std::vector<screens::Tile>& list) {
    std::string out;
    for (const screens::Tile& t : list) out += (out.empty() ? "" : ",") + t.title + "=" + t.detail;
    return out;
}

std::string read(const std::string& path) {
    std::ifstream in(path);
    return {std::istreambuf_iterator<char>(in), {}};
}

}  // namespace

int test() {
    int failures = 0;
    auto check = [&](bool ok, const std::string& what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
        if (!ok) ++failures;
    };

    char made[] = "/tmp/cabinetos-steamgames-XXXXXX";
    if (!mkdtemp(made)) return 1;
    const std::string root = made;
    setenv("HOME", (root + "/home").c_str(), 1);
    setenv("CABINETOS_DRIVES", (root + "/drives").c_str(), 1);
    setenv("CABINETOS_STEAM_SLICE", (root + "/steam.img").c_str(), 1);
    setenv("XDG_RUNTIME_DIR", root.c_str(), 1);
    storage::setRoot(root);
    std::string err;
    if (!storage::ensureTree(&err)) {
        std::fprintf(stderr, "[steam] scratch root unusable: %s\n", err.c_str());
        return 1;
    }

    // ---- The list, a drive in and one out ---------------------------------
    const std::string in = root + "/in/SteamLibrary", out = root + "/out/SteamLibrary";
    const std::string covers = root + "/steam-games/covers";
    storage::makeDirs(in + "/steamapps");
    storage::makeDirs(covers);
    auto write = [&](const std::string& games) {
        cab::writeBytes(root + "/steam-games/games.json", R"({"games":[)" + games + "]}");
    };
    const std::string three =
        R"({"id":30,"name":"The Zebra","size":3000,"library":""},)"
        R"({"id":10,"name":"Mango Game","size":1000,"library":")" + in + R"("},)"
        R"({"id":20,"name":"Away Game","size":2000,"library":")" + out + R"("})";
    write(three + R"(,{"id":0,"name":"No number","size":1,"library":""},{"id":5,"name":"","size":1,"library":""})");
    cab::writeBytes(covers + "/30-small.jpg", std::string("small"));
    cab::writeBytes(covers + "/10-small.jpg", std::string("small"));
    cab::writeBytes(covers + "/10.jpg", std::string("large"));
    {
        const std::vector<Game> all = list();
        check(all.size() == 3 && all[0].number == 30 && all[0].name == "The Zebra" &&
                  all[0].bytes == 3000 && here(all[0]) && here(all[1]) && !here(all[2]),
              "the list as it was written, less an entry with no number and one with no name");
        const romm::Game e = entry(all[1]), s = entry(all[0]);
        check(e.id == -10 && owns(e.id) && numberOf(e.id) == 10 && !owns(10) &&
                  e.coverLargePath == covers + "/10.jpg" && e.coverPath == covers + "/10-small.jpg" &&
                  s.coverLargePath == covers + "/30-small.jpg",
              "a card's id is Steam's number below zero, and its cover the big one, or the small "
              "one until that is there");
        check(catalog::playable(e) && !catalog::coverageFor(e).core,
              "it plays, with no core of the console's");
    }

    // ---- What its page shows ------------------------------------------------
    {
        const std::vector<std::string> shots = {covers + "/10-1.jpg", covers + "/10-2.jpg"};
        cab::writeBytes(covers + "/10.json",
                        std::string(R"({"year":"2017","maker":"A Maker","players":"1 player"})"));
        for (const std::string& shot : shots) cab::writeBytes(shot, std::string("shot"));
        const Page p = page(-10), none = page(-30);
        check(p.year == "2017" && p.maker == "A Maker" && p.players == "1 player" && p.shots == shots,
              "its page has the year, the maker, the players and its screenshots");
        check(none.year.empty() && none.maker.empty() && none.players.empty() && none.shots.empty(),
              "and nothing where Steam's store was not asked yet");
        screens::DetailScreen screen;
        screens::GameDetail d;
        d.steam = true;
        screen.open(d);
        screen.setScreenshots(p.shots);
        check(screen.key(screens::Nav::Activate).action == screens::Action::Play,
              "Play is the first button on its page");
        screen.key(screens::Nav::Down);
        const auto second = [&] { return screen.key(screens::Nav::Activate).action; };
        check(second() == screens::Action::OpenInSteam, "and Open in Steam is where Download is");
        screen.key(screens::Nav::Down);
        check(second() == screens::Action::OpenInSteam,
              "the screenshots are only to look at: Down goes no further than the buttons");
    }

    // ---- RomM, and two people --------------------------------------------
    StandIn romm;
    romm.systems = {{1, "nes", "NES"}, {2, "snes", "SNES"}, {3, "wii", "Wii"}};
    romm.roms = {{100, 1, "Alpha Game", true, "2026-12-20T10:00:00+00:00"},
                 {101, 1, "Nectar Game", false, "2026-12-10T10:00:00+00:00"},
                 {200, 2, "Super Game", true, ""}};
    romm.groups = {{1, "Favorites", false, true, {100, 200}}};
    if (!romm.open()) {
        check(false, "a stand-in RomM on loopback");
        return 1;
    }
    const std::string coreDir = root + "/cores";
    storage::makeDirs(coreDir);
    catalog::setCoreDirectory(coreDir.c_str());
    for (const char* slug : {"nes", "snes"}) {
        romm::Platform p;
        p.slug = slug;
        if (const catalog::Coverage c = catalog::coverageFor(p); c.core)
            cab::writeBytes(coreDir + "/" + catalog::coreFileName(c.core), std::string("core"));
    }
    storage::User me, her;
    me.id = 7;
    me.name = "me";
    her.id = 8;
    her.name = "her";
    for (const storage::User& u : {me, her}) {
        storage::makeDirs(storage::userDir(u));
        accounts::Account a;
        a.id = u.id;
        a.name = u.name;
        check(accounts::add(a, "token", &err), "an account for " + u.name);
    }
    romm::Client client;
    if (!client.setAddress("http://127.0.0.1:" + std::to_string(romm.port), &err)) {
        check(false, "the client reaches the stand-in: " + err);
        romm.close();
        return 1;
    }
    auto loaded = [&](const storage::User& who) {
        romm.person = who.id;
        storage::setCurrentUser(who);
        Library lib = loadLibrary(client, who);
        showPlayable(lib);
        return lib;
    };

    // ---- Who has them ------------------------------------------------------
    const std::string romms = "NES=2 games,SNES=1 game";
    check(tiles(loaded(me).platformTiles).find("Steam") == std::string::npos && !anyHere(),
          "a console with no Steam has no Steam");
    cab::writeBytes(root + "/steam.img", std::string("slice"));
    check(steam::isSetUp(), "Steam set up");
    write("");
    check(tiles(loaded(me).platformTiles).find("Steam") == std::string::npos && !anyHere(),
          "nor has one with nothing installed in it");
    write(three);
    check(anyHere(), "with one installed, a start with no server has something to go on with");
    const uint64_t signed0 = sign(me);
    Library lib = loaded(me);
    const std::string all = tiles(lib.platformTiles);
    check(all.find("SNES=1 game,Steam=2 games") != std::string::npos,
          "the owner has the tile, in its place by name, with the games that are here (" + all + ")");
    check(titles(lib, lib.steam) == "Mango Game,The Zebra",
          "in the order of any grid, a leading The aside (" + titles(lib, lib.steam) + ")");
    check(lib.cards[static_cast<size_t>(lib.steam[0])].shape == kCoverShape &&
              lib.cards[0].shape == kCoverShape &&
              lib.cards[static_cast<size_t>(lib.byRomId.at(100))].shape == design::kCoverShape,
          "its covers have Steam's own shape, and RomM's the one they had");
    check(tiles(loaded(her).platformTiles).find("Steam") == std::string::npos && sign(her) == 0 &&
              loaded(her).steam.empty() && !canStart(-10, her),
          "another person has none of it and can start none of it");
    check(!forPerson(guest::user()) && !shown(guest::user()) && !canStart(-10, guest::user()) &&
              !forPerson(storage::User{}),
          "nor has a guest, nor nobody");

    // ---- What starts one ----------------------------------------------------
    check(canStart(-10, me) && canStart(-30, me) && !canStart(-20, me) && !canStart(-99, me) &&
              !canStart(10, me) && !canStart(0, me),
          "a game on the list with its drive in starts, and no other number does");
    check(steam::requestHandover(10) && read(root + "/cabinetos-next") == "steam 10\n" &&
              steam::requestHandover(10, true) && read(root + "/cabinetos-next") == "steam 10 page\n" &&
              steam::requestHandover() && read(root + "/cabinetos-next") == "steam\n",
          "the session is asked for Steam with the game's number, with its page for Open in Steam, "
          "and for Steam alone for Switch to Steam");

    // ---- Hearts --------------------------------------------------------------
    pressFavorite(me, -10, true);
    pressFavorite(me, -20, true);
    check(favOwed(me).empty() && favoriteList(me).front() == -20,
          "a heart is kept here, first, and none of it is owed to RomM");
    lib = loaded(me);
    check(titles(lib, lib.favorites) == "Mango Game,Alpha Game,Super Game",
          "Favorites has it ahead of RomM's, and not the one whose drive is out (" +
              titles(lib, lib.favorites) + ")");
    storage::makeDirs(out + "/steamapps");
    check(sign(me) != signed0 && arrange(lib, me) && (showPlayable(lib), true) &&
              titles(lib, lib.steam) == "Away Game,Mango Game,The Zebra" &&
              titles(lib, lib.favorites) == "Away Game,Mango Game,Alpha Game,Super Game",
          "its drive plugged in, it is back with its heart");
    check(!arrange(lib, me), "and looked at again, nothing has changed");
    pressFavorite(me, 200, false);
    pressFavorite(me, -20, false);
    check(favOwed(me).size() == 1 && favOwed(me).count(200) &&
              keepFavorites(me, {100}) == std::vector<int>{-10, 100},
          "RomM's list comes again: its own hearts follow it, and Steam's stay");
    pressFavorite(me, 200, true);

    // ---- Recent ---------------------------------------------------------------
    // Between RomM's two, by the time the session noted.
    cab::writeBytes(root + "/steam-games/played", std::string("10 1765800000\n10 1765800100\n"));
    const std::map<int, int64_t> at = played(me);
    check(at.size() == 1 && at.at(-10) == 1765800100 && !storage::exists(root + "/steam-games/played") &&
              played(me) == at && played(her).empty(),
          "what the session noted is the owner's, and is still known once the note is gone");
    cab::writeBytes(root + "/steam-games/played", std::string("10 1797300000 7\nnot a line\n"));
    lib = loaded(me);
    check(titles(lib, lib.shelf) == "Alpha Game,Mango Game,Nectar Game",
          "Recent has it among RomM's, by when it was played (" + titles(lib, lib.shelf) + ")");
    cab::writeBytes(root + "/steam-games/played", std::string("30 1893456000\n"));
    lib = loaded(me);
    check(titles(lib, lib.shelf).rfind("The Zebra,", 0) == 0 && lib.heroIndex == lib.byRomId.at(-30),
          "the last thing played comes first, and is what Resume starts");

    // ---- RomM read again ------------------------------------------------------
    {
        const LibraryRead again = readLibrary(client, askAgain(lib, me));
        Library fresh = lib;
        putLibrary(fresh, again, me);
        showPlayable(fresh);
        check(tiles(fresh.platformTiles) == tiles(lib.platformTiles) &&
                  titles(fresh, fresh.shelf) == titles(lib, lib.shelf) &&
                  titles(fresh, fresh.favorites) == titles(lib, lib.favorites),
              "RomM read again leaves the tile, Recent and the hearts as they were (" +
                  tiles(fresh.platformTiles) + "; " + titles(fresh, fresh.shelf) + "; " +
                  titles(fresh, fresh.favorites) + ")");
    }

    // ---- Search -----------------------------------------------------------------
    check(titles(lib, matching(lib, "GAME")) == "Away Game,Mango Game" &&
              titles(lib, matching(lib, "zeb")) == "The Zebra" && matching(lib, "").empty() &&
              matching(lib, "nectar").empty(),
          "Search finds them by any part of the name, whatever the capitals, and none of RomM's");

    // ---- Hidden ---------------------------------------------------------------------
    {
        Library less = lib;
        hiddensystems::hide(less, {{kSlug, "Steam"}});
        showPlayable(less);
        check(tiles(less.platformTiles).find("Steam") == std::string::npos &&
                  tiles(less.hiddenTiles) == "Steam=3 games" && matching(less, "game").empty() &&
                  titles(less, less.favorites) == "Super Game,Alpha Game" &&
                  titles(less, less.shelf) == "Alpha Game,Nectar Game",
              "hidden as any system is, it is gone from the Library, Home and Search (" +
                  titles(less, less.shelf) + "; " + titles(less, less.favorites) + ")");
        hiddensystems::hide(less, {});
        showPlayable(less);
        check(tiles(less.platformTiles) == tiles(lib.platformTiles) &&
                  titles(less, less.shelf) == titles(lib, lib.shelf),
              "and comes back");
        steam::setHidden(true);
        check(sign(me) == 0 && arrange(less, me) && (showPlayable(less), true) &&
                  tiles(less.platformTiles).find("Steam") == std::string::npos &&
                  titles(less, less.favorites) == "Super Game,Alpha Game" && !canStart(-10, me),
              "Hide Steam takes it all away");
        steam::setHidden(false);
        check(arrange(less, me) && (showPlayable(less), true) &&
                  titles(less, less.favorites) == titles(lib, lib.favorites),
              "and Show Steam brings it back, hearts and all");
    }

    // ---- With no server ----------------------------------------------------------------
    storage::setCurrentUser(me);
    {
        Library off = offlineLibrary();
        showPlayable(off);
        check(tiles(off.platformTiles) == "Steam=3 games" && titles(off, off.shelf) == "The Zebra,Mango Game" &&
                  titles(off, off.favorites) == "Mango Game",
              "with no server it is all there still (" + tiles(off.platformTiles) + "; " +
                  titles(off, off.shelf) + "; " + titles(off, off.favorites) + ")");
        check(noSystems(off), "and RomM is still known to have given no system");
    }
    storage::setCurrentUser(her);
    check(offlineLibrary().steam.empty() && offlineLibrary().platformTiles.empty(),
          "and only for the owner");
    check(romm.belowZero == 0, "RomM was never asked about a Steam game");

    // ---- Removed -------------------------------------------------------------------------
    forget();
    check(!anyHere() && list().empty() && cab::listNames(covers).empty() && !storage::exists(root + "/steam-games/played") &&
              favoriteList(me).size() == 3 && played(me).size() == 2,
          "Steam removed, its list and covers go, and the person's hearts are kept");

    // ---- Where the covers of a row are -------------------------------------------------------
    {
        const float w = 240.0f, gap = 40.0f;
        std::vector<design::Card> cards(4);
        cards[1].shape = cards[2].shape = kCoverShape;
        bool same = true;
        const rowplaces::Places plain(cards, {0, 3, 0, 3}, w, gap);
        for (size_t s = 0; s < 4; ++s)
            same = same && plain.x(s) == static_cast<float>(s) * (w + gap) && plain.width(s) == w;
        check(same && plain.x(4) == 4.0f * (w + gap), "a row with no Steam game is where it always was, to the bit");
        bool even = true;
        for (const std::vector<int>& row : {std::vector<int>{1, 0, 3}, {0, 3, 1}, {0, 1, 2, 3}, {1, 2}}) {
            const rowplaces::Places p(cards, row, w, gap);
            for (size_t s = 0; s < row.size(); ++s) {
                const float own = 320.0f * cards[static_cast<size_t>(row[s])].shape;
                even = even && std::fabs(p.width(s) - own) < 0.01f &&
                       std::fabs(p.x(s + 1) - p.x(s) - own - gap) < 0.01f;
            }
        }
        check(even, "with one first, last, or two side by side, each has its own width and every gap is even");
        const rowplaces::Places from(cards, {1, 2, 1, 2, 1, 2}, w, gap), to(cards, {0, 3, 0, 3, 0, 3}, w, gap);
        check(to.nearest(from.middle(0)) == 0 && to.nearest(from.middle(5)) == 4 &&
                  from.nearest(to.middle(5)) == 5 && plain.nearest(plain.middle(2)) == 2,
              "Up and Down land on the cover whose middle is nearest");
        // One joining the row, then leaving it: every other cover sets off from
        // where it stood and ends where the gaps are even (glideRow).
        const std::vector<int> without = {0, 3}, with = {0, 1, 3};
        auto glided = [&](const std::vector<int>& before, const std::vector<int>& now) {
            const rowplaces::Places had(cards, before, w, gap), has(cards, now, w, gap);
            std::vector<glide::Point> was, is;
            for (size_t s = 0; s < before.size(); ++s) was.push_back({had.x(s), 0.0f});
            for (size_t s = 0; s < now.size(); ++s) is.push_back({has.x(s), 0.0f});
            const std::vector<int> from = glide::follow(before, now, [](int a, int b) { return a == b; });
            glide::Glide g;
            g.start(from, was, is);
            bool ok = g.going();
            for (size_t s = 0; s < now.size(); ++s)
                ok = ok && (from[s] < 0 ? g.look(s).coming
                                        : std::fabs(has.x(s) + g.look(s).dx - had.x(static_cast<size_t>(from[s]))) < 0.01f);
            const float moved = std::fabs(has.x(now.size() - 1) - had.x(before.size() - 1));
            return ok && std::fabs(moved - 320.0f * kCoverShape - gap) < 0.01f;
        };
        check(glided(without, with) && glided(with, without),
              "one joining or leaving moves the covers after it by its own width and a gap, from where they stood");
    }

    storage::setCurrentUser(storage::User{});
    romm.close();
    storage::removeEntry(root);
    std::printf("%s\n", failures ? "steam games test: FAILED" : "steam games test: passed");
    return failures ? 1 : 0;
}

}  // namespace steamgames
