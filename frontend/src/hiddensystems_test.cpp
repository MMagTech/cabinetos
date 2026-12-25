// `--hidden-systems-test` (#886, hiddensystems.h): what a person hides from the
// Library, against a stand-in RomM on loopback inside the test and no other
// network, and with no screen. Two people hiding different systems, Arcade as
// one, the collections' exact counts and the one emptied and brought back,
// Home's 40 favorites and 16 recent, Search, the library off the drive, a
// count RomM does not answer, everything hidden, and the list kept across a
// restart. The stand-in filters as RomM 5.5.2 did on the maintainer's server.

#include "hiddensystems.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "accounts.h"
#include "arcadematch.h"
#include "cache.h"
#include "catalog.h"
#include "fileio.h"
#include "guest.h"
#include "library.h"
#include "romm.h"
#include "storage.h"

namespace hiddensystems {
namespace {

struct System {
    int id;
    const char* slug;
    const char* name;
};
struct Rom {
    int id;
    int system;
    std::string name;
    bool favorite = false;
    std::string played;   // RomM's time, or never
};
struct Group {
    int id;
    std::string name;
    bool smart = false, favorite = false;
    std::vector<int> games;
};

// A RomM with a small library, which filters its lists as RomM does.
struct StandIn {
    std::vector<System> systems;
    std::vector<Rom> roms;
    std::vector<Group> groups;
    std::atomic<int> person{7};         // who is asking, and whose the collections are
    std::atomic<bool> idsFail{false};   // the hidden systems' games are not answered
    std::atomic<int> idsAsked{0};
    std::atomic<int> recentAsked{0};
    int fd = -1, port = 0;
    std::thread th;
    std::atomic<bool> stop{false};

    bool open() {
        fd = ::socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        socklen_t len = sizeof a;
        if (fd < 0 || bind(fd, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 ||
            listen(fd, 16) != 0 || getsockname(fd, reinterpret_cast<sockaddr*>(&a), &len) != 0)
            return false;
        port = ntohs(a.sin_port);
        th = std::thread([this] {
            while (!stop) {
                pollfd p{fd, POLLIN, 0};
                if (poll(&p, 1, 20) <= 0) continue;
                if (const int c = accept(fd, nullptr, nullptr); c >= 0) answer(c);
            }
        });
        return true;
    }
    void close() {
        stop = true;
        if (th.joinable()) th.join();
        if (fd >= 0) ::close(fd);
    }

    void answer(int c) {
        std::string in;
        char buf[4096];
        while (!stop && in.find("\r\n\r\n") == std::string::npos) {
            pollfd p{c, POLLIN, 0};
            if (poll(&p, 1, 20) <= 0) continue;
            const ssize_t n = ::recv(c, buf, sizeof buf, 0);
            if (n <= 0) break;
            in.append(buf, static_cast<size_t>(n));
        }
        const size_t from = in.find(' ') + 1, to = in.find(' ', from);
        int status = 200;
        const std::string body = page(in.substr(from, to - from), &status);
        const std::string head = "HTTP/1.1 " + std::to_string(status) + " x\r\nContent-Length: " +
                                 std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n";
        ::send(c, head.data(), head.size(), MSG_NOSIGNAL);
        ::send(c, body.data(), body.size(), MSG_NOSIGNAL);
        ::close(c);
    }

    // Every value a query gives a name, in order.
    static std::vector<std::string> values(const std::string& path, const std::string& name) {
        std::vector<std::string> out;
        for (size_t at = path.find('?'); at != std::string::npos; at = path.find('&', at + 1)) {
            const size_t end = path.find('&', at + 1);
            const std::string one = path.substr(at + 1, end == std::string::npos ? end : end - at - 1);
            if (one.rfind(name + "=", 0) == 0) out.push_back(one.substr(name.size() + 1));
        }
        return out;
    }
    static int number(const std::string& path, const std::string& name, int without) {
        const auto v = values(path, name);
        return v.empty() ? without : std::atoi(v.front().c_str());
    }

    std::string entry(const Rom& r) const {
        const auto s = std::find_if(systems.begin(), systems.end(),
                                    [&](const System& x) { return x.id == r.system; });
        const std::string id = std::to_string(r.id), system = std::to_string(r.system);
        return R"({"id":)" + id + R"(,"platform_id":)" + system + R"(,"platform_slug":")" + s->slug +
               R"(","platform_fs_slug":")" + s->slug + R"(","platform_display_name":")" + s->name +
               R"(","name":")" + r.name + R"(","fs_name":")" + r.name +
               R"(.zip","path_cover_small":"/assets/romm/resources/roms/)" + system + "/" + id +
               R"(/cover/small.png","updated_at":"2026-12-01T00:00:00+00:00","rom_user":{"last_played":)" +
               (r.played.empty() ? "null" : "\"" + r.played + "\"") + "}}";
    }

    std::string lists(bool smart) const {
        std::string out;
        for (const Group& g : groups) {
            if (g.smart != smart) continue;
            std::string ids, art;
            for (const int id : g.games) ids += (ids.empty() ? "" : ",") + std::to_string(id);
            for (const Rom& r : roms)
                if (std::count(g.games.begin(), g.games.end(), r.id))
                    art += std::string(art.empty() ? "" : ",") + "\"/assets/romm/resources/roms/" +
                           std::to_string(r.system) + "/" + std::to_string(r.id) + "/cover/small.png\"";
            out += (out.empty() ? "" : ",") + (R"({"id":)" + std::to_string(g.id)) +
                   R"(,"user_id":)" + std::to_string(person) + R"(,"owner_username":"me","name":")" + g.name + R"(","rom_count":)" +
                   std::to_string(g.games.size()) + R"(,"is_favorite":)" +
                   (g.favorite ? "true" : "false") + R"(,"path_cover_small":null,"path_covers_small":[)" +
                   art + R"(],"updated_at":"2026-12-01T00:00:00+00:00","rom_ids":[)" + ids + "]}";
        }
        return "[" + out + "]";
    }

    std::string page(const std::string& path, int* status) {
        const std::string at = path.substr(0, path.find('?'));
        if (at == "/api/heartbeat") return R"({"SYSTEM":{"VERSION":"5.5.2"}})";
        if (at == "/api/users/me") return R"({"id":)" + std::to_string(person) + "}";
        if (at == "/api/collections") return lists(false);
        if (at == "/api/collections/smart") return lists(true);
        if (at == "/api/platforms") {
            std::string out;
            for (const System& s : systems)
                out += (out.empty() ? "" : ",") + (R"({"id":)" + std::to_string(s.id)) +
                       R"(,"slug":")" + s.slug + R"(","fs_slug":")" + s.slug + R"(","name":")" +
                       s.name + R"(","rom_count":)" +
                       std::to_string(std::count_if(roms.begin(), roms.end(),
                                                    [&](const Rom& r) { return r.system == s.id; })) +
                       R"(,"updated_at":"2026-12-01T00:00:00+00:00"})";
            return "[" + out + "]";
        }
        if (at.rfind("/api/roms/", 0) == 0) {
            const int id = std::atoi(at.c_str() + 10);
            for (const Rom& r : roms)
                if (r.id == id) return entry(r);
        }
        if (at != "/api/roms") {
            *status = 404;
            return "{}";
        }
        const bool ids = values(path, "with_rom_id_index") == std::vector<std::string>{"true"};
        const bool recent = !values(path, "last_played").empty();
        idsAsked += ids;
        recentAsked += recent;
        if (ids && idsFail) {
            *status = 500;
            return "{}";
        }
        const auto systemsAsked = values(path, "platform_ids");
        const int plain = number(path, "collection_id", 0);
        const int smart = number(path, "smart_collection_id", 0);
        const auto words = values(path, "search_term");
        std::vector<const Rom*> found;
        for (const Rom& r : roms) {
            if (!systemsAsked.empty() && std::find(systemsAsked.begin(), systemsAsked.end(),
                                                   std::to_string(r.system)) == systemsAsked.end())
                continue;
            if (plain + smart > 0 && std::none_of(groups.begin(), groups.end(), [&](const Group& g) {
                    return g.id == plain + smart && g.smart == (smart > 0) &&
                           std::count(g.games.begin(), g.games.end(), r.id);
                }))
                continue;
            if (!words.empty() && r.name.find(words.front()) == std::string::npos) continue;
            if (recent && r.played.empty()) continue;
            if (!values(path, "favorite").empty() &&
                (!r.favorite || !values(path, "updated_after").empty()))
                continue;
            found.push_back(&r);
        }
        if (recent)
            std::stable_sort(found.begin(), found.end(),
                             [](const Rom* a, const Rom* b) { return a->played > b->played; });
        std::string items, index;
        const size_t first = static_cast<size_t>(number(path, "offset", 0));
        const size_t limit = static_cast<size_t>(number(path, "limit", 50));
        for (size_t i = first; i < found.size() && i < first + limit; ++i)
            items += (items.empty() ? "" : ",") + entry(*found[i]);
        if (ids)
            for (const Rom* r : found) index += (index.empty() ? "" : ",") + std::to_string(r->id);
        return R"({"items":[)" + items + R"(],"total":)" + std::to_string(found.size()) +
               R"(,"rom_id_index":[)" + index + "]}";
    }
};

std::string tiles(const std::vector<screens::Tile>& list) {
    std::string out;
    for (const screens::Tile& t : list) out += (out.empty() ? "" : ",") + t.title + "=" + t.detail;
    return out;
}

const screens::Tile* tileOf(const std::vector<screens::Tile>& list, const std::string& title) {
    for (const screens::Tile& t : list)
        if (t.title == title) return &t;
    return nullptr;
}

// How many of a row's games are on a system.
long on(const Library& lib, const std::vector<int>& row, const char* slug) {
    return std::count_if(row.begin(), row.end(), [&](int i) {
        return lib.games[static_cast<size_t>(i)].platformSlug == slug;
    });
}

}  // namespace

int test() {
    int failures = 0;
    auto check = [&](bool ok, const std::string& what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
        if (!ok) ++failures;
    };

    char root[] = "/tmp/cabinetos-hidden-XXXXXX";
    if (!mkdtemp(root)) return 1;
    setenv("HOME", (std::string(root) + "/home").c_str(), 1);
    setenv("CABINETOS_DRIVES", (std::string(root) + "/drives").c_str(), 1);
    storage::setRoot(root);
    std::string err;
    if (!storage::ensureTree(&err)) {
        std::fprintf(stderr, "[library] scratch root unusable: %s\n", err.c_str());
        return 1;
    }

    // THE SERVER: 50 NES, 50 SNES, 3 and 2 games in two arcade folders, and one
    // on a system this console does not play. Favorites are 30 SNES then 45
    // NES, more than Home's row holds; the last 40 played are SNES and NES in
    // turn, SNES first.
    StandIn romm;
    romm.systems = {{1, "nes", "NES"},        {2, "snes", "SNES"},  {3, "arcade", "FBNEO"},
                    {4, "cps2", "Capcom II"}, {5, "jaguar", "Jaguar"}};
    for (int i = 0; i < 50; ++i) {
        char at[40];
        std::snprintf(at, sizeof at, "2026-11-%02dT10:00:00+00:00", 28 - i);
        romm.roms.push_back({200 + i, 2, "Super " + std::to_string(i), i < 30, i < 20 ? at : ""});
        std::snprintf(at, sizeof at, "2026-11-%02dT09:00:00+00:00", 28 - i);
        romm.roms.push_back({100 + i, 1, "Game " + std::to_string(i), i < 45, i < 20 ? at : ""});
    }
    for (int i = 0; i < 5; ++i)
        romm.roms.push_back({300 + i, i < 3 ? 3 : 4, "coin" + std::to_string(i), false, ""});
    romm.roms.push_back({400, 5, "Game Jaguar", false, ""});
    Group favs{1, "Favorites", false, true, {}};
    for (const Rom& r : romm.roms)
        if (r.favorite) favs.games.push_back(r.id);
    romm.groups = {favs,
                   {2, "All Super", false, false, {200, 201, 202}},
                   {3, "Mixed", false, false, {200, 201, 100, 101, 102, 300, 303, 400}},
                   {4, "Nothing yet", false, false, {}},
                   {2, "Smart", true, false, {203, 110, 304}}};
    if (!romm.open()) {
        check(false, "a stand-in RomM on loopback");
        return 1;
    }

    // Cores for its systems, so their games play: no core's bytes.
    const std::string coreDir = std::string(root) + "/cores";
    storage::makeDirs(coreDir);
    catalog::setCoreDirectory(coreDir.c_str());
    for (const char* slug : {"nes", "snes", "arcade"}) {
        romm::Platform p;
        p.slug = slug;
        if (const catalog::Coverage c = catalog::coverageFor(p); c.core)
            cab::writeBytes(coreDir + "/" + catalog::coreFileName(c.core), std::string("core"));
    }
    std::string coins = "# fbneo\n";
    for (int i = 0; i < 5; ++i) coins += "coin" + std::to_string(i) + " w - 00000001:100\n";
    cab::writeBytes(coreDir + "/" + catalog::coreFileName("fbneo_libretro"), std::string("core"));
    cab::writeBytes(coreDir + "/fbneo_libretro.catalogue", coins);
    arcadematch::setDirectory(coreDir);

    storage::User me, her;
    me.id = 7;
    me.name = "me";
    her.id = 8;
    her.name = "her";
    for (const storage::User& u : {me, her}) storage::makeDirs(storage::userDir(u));
    romm::Client client;
    if (!client.setAddress("http://127.0.0.1:" + std::to_string(romm.port), &err)) {
        check(false, "the client reaches the stand-in: " + err);
        romm.close();
        return 1;
    }
    // What App::setHidden and takeHiddenGames do, one after the other.
    auto change = [&](Library& lib, const List& hidden) {
        hide(lib, hidden);
        const std::string of = hiddenQuery(lib.platforms, lib.hidden);
        if (of.empty()) return;
        Games games;
        fetchGames(client, of, &games, nullptr);
        lib.hiddenGames = std::move(games);
        buildCollectionTiles(lib);
    };
    const std::string everySystem = "Arcade=5 games,NES=50 games,SNES=50 games";
    const std::string everyCollection =
        "Favorites=75 games,All Super=3 games,Mixed=8 games,Nothing yet=0 games,Smart=3 games";

    // ---- The list --------------------------------------------------------
    check(keyOf("cps2") == "arcade" && keyOf("teknoparrot") == "arcade" && keyOf("snes") == "snes",
          "every arcade folder is one system, Arcade, and any other is itself");
    check(of(me).empty(), "nobody has hidden anything to start with");
    check(keep(me, {{"snes", "SNES"}}) && keep(her, {{"arcade", "Arcade"}, {"nes", "NES"}}) &&
              of(me) == List{{"snes", "SNES"}} &&
              of(her) == List{{"arcade", "Arcade"}, {"nes", "NES"}},
          "each person's list is their own, and is there after a restart");
    check(!keep(storage::User{}, {{"snes", "SNES"}}) && of(storage::User{}).empty(),
          "with nobody signed in there is none to keep");
    {
        accounts::Account owner;
        owner.id = me.id;
        owner.name = me.name;
        std::string err;
        check(accounts::add(owner, "token", &err) && of(guest::user()) == of(me) &&
                  !keep(guest::user(), {{"nes", "NES"}}) && of(guest::user()) == of(me),
              "a guest has the owner's, and cannot change it");
    }

    // ---- Two people, one server ------------------------------------------
    const Library mine = loadLibrary(client, me);
    romm.person = her.id;
    const Library hers = loadLibrary(client, her);
    check(tiles(mine.platformTiles) == "Arcade=5 games,NES=50 games",
          "SNES hidden: its tile is gone and the rest are as they were (" + tiles(mine.platformTiles) + ")");
    check(tiles(hers.platformTiles) == "SNES=50 games",
          "another person at the same console has their own, both arcade folders gone with Arcade");
    check(mine.platformNames.size() == 5 && hers.platformNames.size() == 5,
          "the names Downloads goes by are every system's, hidden or not");

    // ---- Collections -----------------------------------------------------
    check(tiles(mine.collectionTiles) ==
              "Favorites=45 games,Mixed=6 games,Nothing yet=0 games,Smart=2 games",
          "each collection has the exact count of what is left before it is opened, one with "
          "nothing left has no tile, and an empty one keeps its own (" +
              tiles(mine.collectionTiles) + ")");
    check(mine.collectionsHidden == 1, "and the console knows one is out for that reason");
    check(tileOf(mine.collectionTiles, "Mixed")->cover.find("/roms/2/") == std::string::npos &&
              !tileOf(mine.collectionTiles, "Mixed")->cover.empty(),
          "its picture is a game's that is still shown");
    {
        Library lib = mine;
        bool exact = true;
        for (screens::Tile& t : lib.collectionTiles) {
            if (!t.enterable || t.title == "Mixed") continue;
            const int said = t.counted;
            exact = exact && loadTileGames(client, lib, t) &&
                    static_cast<int>(t.cards.size()) == said && on(lib, t.cards, "snes") == 0 &&
                    static_cast<int>(t.total) == said;
        }
        check(exact, "opened, each holds just as many, none of them on the hidden system");
        screens::Tile mixed = *tileOf(lib.collectionTiles, "Mixed");
        loadTileGames(client, lib, mixed);
        check(mixed.detail == "5 of 6" && mixed.cards.size() == 5,
              "\"of\" is only for a game this console cannot play, its total without the hidden "
              "ones (" + mixed.detail + ")");
        const std::string id = tileOf(lib.collectionTiles, "Mixed")->query;
        check(id == "collection_id=3" && ask(lib, id) != id && ask(lib, "platform_ids=1") == "platform_ids=1",
              "a tile is still itself: the systems shown are added as RomM is asked, and never to "
              "a system's own list");
    }

    // ---- Home ------------------------------------------------------------
    check(mine.favorites.size() == 40 && on(mine, mine.favorites, "nes") == 40,
          "Favorites still holds 40, the 30 hidden ones ahead of them taking no place");
    check(mine.shelf.size() == kRecentGames && on(mine, mine.shelf, "nes") == 16,
          "Recent still holds 16, all on systems that show");
    check(hers.shelf.size() == kRecentGames && on(hers, hers.shelf, "snes") == 16, "hers too");

    // ---- At the TV: hidden, and brought back, from what is in hand ----------
    {
        storage::User other;
        other.id = 9;
        other.name = "other";
        romm.person = other.id;
        romm.idsAsked = 0;
        romm.recentAsked = 0;
        Library lib = loadLibrary(client, other);
        check(romm.idsAsked == 0 && romm.recentAsked == 1 && tiles(lib.platformTiles) == everySystem &&
                  tiles(lib.collectionTiles) == everyCollection && lib.collectionsHidden == 0,
              "with nothing hidden RomM is asked nothing more, and everything is there");
        const std::vector<int> recent = lib.shelf, favorites = lib.favorites;
        screens::Tile& super = lib.collectionTiles[1];
        loadTileGames(client, lib, super);
        lib.platformTiles[2].cover = "/art/snes";

        screens::LibraryScreen screen;
        screen.build(lib.platformTiles, lib.collectionTiles);
        screen.focusTile(1);
        change(lib, {{"nes", "NES"}});
        screen.refresh(lib.platformTiles, lib.collectionTiles, false);
        check(screen.focusedTile() == 1 && screen.visible()[1].title == "SNES",
              "the tile hidden gives the highlight to the one that takes its place");
        change(lib, {{"nes", "NES"}, {"snes", "SNES"}});
        screen.refresh(lib.platformTiles, lib.collectionTiles, false);
        check(screen.focusedTile() == 0 && tiles(lib.platformTiles) == "Arcade=5 games",
              "and the last to the one before it");
        check(lib.shelf.empty() && lib.favorites.empty() && lib.heroIndex == -1,
              "Home has nothing of theirs left, and nothing to resume");
        check(!tileOf(lib.collectionTiles, "All Super") && !tileOf(lib.collectionTiles, "Favorites") &&
                  tileOf(lib.collectionTiles, "Mixed")->detail == "3 games",
              "the collections with nothing left have no tile, and the others their new count");
        change(lib, {{"nes", "NES"}});
        check(tileOf(lib.platformTiles, "SNES")->cover == "/art/snes" &&
                  on(lib, lib.shelf, "snes") == 8 && lib.shelf.size() == 8,
              "one brought back: its tile as it was, and its games on Home with no read of RomM");
        check(tileOf(lib.collectionTiles, "All Super") &&
                  tileOf(lib.collectionTiles, "All Super")->detail == "3 games",
              "and the collection it emptied has its tile again");
        change(lib, {});
        check(tiles(lib.platformTiles) == everySystem && tiles(lib.collectionTiles) == everyCollection &&
                  lib.shelf == recent && lib.favorites == favorites && lib.hiddenTiles.empty(),
              "with the last, everything is as it was before");

        // A collection already opened, then a system in it hidden.
        screens::Tile& mixed = lib.collectionTiles[2];
        loadTileGames(client, lib, mixed);
        const size_t before = mixed.cards.size();
        hide(lib, {{"snes", "SNES"}});
        check(before == 7 && gridOrder(lib, *tileOf(lib.collectionTiles, "Mixed")).size() == 5 &&
                  tileOf(lib.collectionTiles, "Mixed")->loadedAtMs == 0,
              "a collection opened before opens without them, and is read again as it does");

        // Read again, as a minute later.
        lib = loadLibrary(client, other);
        change(lib, {{"snes", "SNES"}});
        putLibrary(lib, readLibrary(client, askAgain(lib, other)), other);
        check(lib.shelf.size() == kRecentGames && on(lib, lib.shelf, "nes") == 16 &&
                  lib.favorites.size() == 40 && on(lib, lib.favorites, "nes") == 40 &&
                  tileOf(lib.collectionTiles, "Mixed")->detail == "6 games",
              "read again, Recent and Favorites fill up from the systems that show");
        const LibraryRead old = readLibrary(client, askAgain(lib, other));
        change(lib, {{"arcade", "Arcade"}});
        putLibrary(lib, old, other);
        check(tileOf(lib.collectionTiles, "Mixed")->detail == "6 games" &&
                  tileOf(lib.collectionTiles, "All Super") && lib.hiddenGames.ids.count(300),
              "an answer to what was hidden before changes no count");
    }

    // ---- Arcade, whole ----------------------------------------------------
    {
        romm.person = her.id;
        Library lib = hers;
        change(lib, {{"nes", "NES"}});
        const screens::Tile* arcade = tileOf(lib.platformTiles, "Arcade");
        check(arcade && arcade->detail == "5 games" && arcade->query == "platform_ids=3&platform_ids=4" &&
                  hiddenQuery(lib.platforms, {{"arcade", "Arcade"}}) == arcade->query,
              "Arcade comes back as the one tile it was, with every folder");
        const LibraryRead read = readLibrary(client, askAgain(lib, her));
        lib.hidden = {{"arcade", "Arcade"}};
        LibraryRead more = read;
        romm::Platform another;
        another.id = 6;
        another.slug = "model3";
        another.name = "Model 3";
        another.romCount = 4;
        more.platforms.push_back(another);
        putLibrary(lib, more, her);
        check(!tileOf(lib.platformTiles, "Arcade") && lib.hiddenTiles.size() == 1 &&
                  lib.hiddenTiles[0].detail == "9 games",
              "and a new arcade folder on RomM is hidden with the rest");
    }

    // ---- Search ------------------------------------------------------------
    {
        Library lib = mine;
        std::vector<romm::Game> all, left;
        int allCount = 0, leftCount = 0;
        client.fetchRoms("search_term=1", 200, &all, nullptr, &allCount);
        client.fetchRoms(ask(lib, "search_term=1"), 200, &left, nullptr, &leftCount);
        const int hiddenOnes = static_cast<int>(std::count_if(
            all.begin(), all.end(), [](const romm::Game& g) { return g.platformSlug == "snes"; }));
        check(hiddenOnes > 0 && leftCount == allCount - hiddenOnes,
              "Search asks RomM for the systems that show, so its count and its first 40 are theirs");
        check(on(lib, searchOrder(lib, all), "snes") == 0 &&
                  searchOrder(lib, all) == searchOrder(lib, left),
              "and shows none of the others whoever answered");
    }

    // ---- RomM does not say which games are hidden ----------------------------
    {
        romm.person = me.id;
        romm.idsFail = true;
        Library lib = loadLibrary(client, me);
        check(tiles(lib.collectionTiles) == everyCollection && lib.platformTiles.size() == 2 &&
                  on(lib, lib.shelf, "snes") == 0,
              "the hidden games not answered for: the collections say RomM's own counts, and "
              "everything else is hidden all the same");
        screens::Tile mixed = *tileOf(lib.collectionTiles, "Mixed");
        loadTileGames(client, lib, mixed);
        check(mixed.cards.size() == 5, "a collection opens on what is left of it");
        romm.idsFail = false;
        putLibrary(lib, readLibrary(client, askAgain(lib, me)), me);
        check(tileOf(lib.collectionTiles, "Mixed")->detail == "6 games", "until RomM does");
        romm.idsFail = true;
        putLibrary(lib, readLibrary(client, askAgain(lib, me)), me);
        check(tileOf(lib.collectionTiles, "Mixed")->detail == "6 games",
              "and one time it does not, later, keeps the counts there were");
        romm.idsFail = false;
    }

    // ---- Everything hidden ---------------------------------------------------
    {
        keep(her, {{"arcade", "Arcade"}, {"nes", "NES"}, {"snes", "SNES"}});
        romm.person = her.id;
        Library lib = loadLibrary(client, her);
        check(lib.platformTiles.empty() && lib.shelf.empty() && lib.favorites.empty() &&
                  !noSystems(lib) && noSystems(Library{}),
              "every system hidden is not a library that did not load");
        change(lib, {{"arcade", "Arcade"}, {"nes", "NES"}});
        check(tiles(lib.platformTiles) == "SNES=50 games", "and one brought back is there");
    }

    // ---- Off the drive ---------------------------------------------------------
    {
        romm::Game g;
        const std::string drive = storage::cacheDir(storage::locations().front());
        for (const int id : {100, 200, 303}) {
            client.fetchGame(id, &g, nullptr);
            cache::rememberGame(id, gameRecordJson(g));
            storage::makeDirs(drive + "/" + g.platformSlug);
            cab::writeBytes(drive + "/" + g.platformSlug + "/" + storage::entryName(id, g.name),
                            std::string("game"));
        }
        storage::setCurrentUser(me);
        Library lib = offlineLibrary();
        check(tiles(lib.platformTiles) == "Arcade=1 game,NES=1 game" && lib.shelf.size() == 2 &&
                  on(lib, lib.shelf, "snes") == 0,
              "with no server, the hidden system is hidden too (" + tiles(lib.platformTiles) + ")");
        hide(lib, {});
        check(tiles(lib.platformTiles) == "Arcade=1 game,NES=1 game,SNES=1 game" &&
                  tileOf(lib.platformTiles, "SNES")->cards.size() == 1 && lib.shelf.size() == 3,
              "and comes back with its games");
        hide(lib, {{"arcade", "Arcade"}});
        check(tiles(lib.platformTiles) == "NES=1 game,SNES=1 game", "Arcade by any of its folders");
        storage::setCurrentUser(storage::User{});
    }

    // ---- The last one brought back ------------------------------------------
    romm.person = me.id;
    check(keep(me, {}) && of(me).empty() && of(her).size() == 3 &&
              tiles(loadLibrary(client, me).platformTiles) == everySystem,
          "nothing hidden any more is nothing hidden at the next start, and hers are still hers");

    romm.close();
    storage::removeEntry(root);
    std::printf("%s\n", failures ? "hidden systems test: FAILED" : "hidden systems test: passed");
    return failures ? 1 : 0;
}

}  // namespace hiddensystems
