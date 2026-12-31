// The games installed in Steam, in the Library (steamgames.h, #908). The App's
// side is at the end. --steam-games-test is in steamgames_test.cpp.

#include "steamgames.h"

#include <json-c/json.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <sstream>
#include <utility>

#include "app.h"

#include "accounts.h"
#include "fileio.h"
#include "library.h"
#include "steam.h"
#include "storage.h"

namespace steamgames {

namespace {

// What /usr/libexec/cabinetos-steam-games and cabinetos-steam-watch write.
std::string folder() { return storage::root() + "/steam-games"; }
std::string listPath() { return folder() + "/games.json"; }
std::string coversDir() { return folder() + "/covers"; }
std::string notesPath() { return folder() + "/played"; }
std::string playedPath(const storage::User& who) {
    return storage::userDir(who) + "/steam-played.json";
}

std::string lower(std::string t) {
    for (char& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return t;
}

// The name without its leading article, as RomM's sort key has it, so the
// letters down the side of the grid mean what they do in any other.
std::string sortKey(const std::string& name) {
    const std::string t = lower(name);
    for (const char* article : {"the ", "an ", "a "})
        if (t.rfind(article, 0) == 0) return t.substr(std::string(article).size());
    return t;
}

}  // namespace

std::vector<Game> list() {
    std::vector<Game> out;
    json_object* o = json_object_from_file(listPath().c_str());
    json_object* games = nullptr;
    if (o && json_object_is_type(o, json_type_object) &&
        json_object_object_get_ex(o, "games", &games) && json_object_is_type(games, json_type_array)) {
        for (size_t i = 0; i < json_object_array_length(games); ++i) {
            json_object* one = json_object_array_get_idx(games, i);
            json_object* v = nullptr;
            Game g;
            if (json_object_object_get_ex(one, "id", &v)) g.number = json_object_get_int(v);
            if (json_object_object_get_ex(one, "name", &v)) g.name = json_object_get_string(v);
            if (json_object_object_get_ex(one, "size", &v)) g.bytes = json_object_get_int64(v);
            if (json_object_object_get_ex(one, "library", &v)) g.library = json_object_get_string(v);
            if (g.number > 0 && !g.name.empty()) out.push_back(std::move(g));
        }
    }
    json_object_put(o);
    return out;
}

bool here(const Game& g) { return g.library.empty() || storage::exists(g.library + "/steamapps"); }

romm::Game entry(const Game& g) {
    romm::Game e;
    e.id = -g.number;
    e.platformSlug = kSlug;
    e.platformName = "Steam";
    e.name = e.fsName = g.name;
    e.sortKey = sortKey(g.name);
    e.sizeBytes = g.bytes;
    const std::string cover = coversDir() + "/" + std::to_string(g.number);
    const std::string small = cover + "-small.jpg", large = cover + ".jpg";
    if (storage::exists(small)) e.coverPath = e.coverLargePath = small;
    if (storage::exists(large)) e.coverLargePath = large;
    if (e.coverPath.empty()) e.coverPath = e.coverLargePath;
    return e;
}

Page page(int id) {
    Page p;
    const std::string of = coversDir() + "/" + std::to_string(numberOf(id));
    json_object* o = json_object_from_file((of + ".json").c_str());
    if (o && json_object_is_type(o, json_type_object)) {
        for (const auto& [key, to] : {std::pair{"year", &p.year}, {"maker", &p.maker}, {"players", &p.players}})
            if (json_object* v = nullptr; json_object_object_get_ex(o, key, &v) && v)
                *to = json_object_get_string(v);
    }
    json_object_put(o);
    for (int i = 1; i <= 3; ++i)
        if (std::string shot = of + "-" + std::to_string(i) + ".jpg"; storage::exists(shot))
            p.shots.push_back(std::move(shot));
    return p;
}

bool forPerson(const storage::User& who) { return who.valid() && who.id == accounts::ownerId(); }

bool shown(const storage::User& who) {
    return steam::isSetUp() && !steam::hidden() && forPerson(who);
}

bool anyHere() {
    if (!steam::isSetUp() || steam::hidden()) return false;
    const std::vector<Game> games = list();
    return std::any_of(games.begin(), games.end(), here);
}

void load(Library& lib, const storage::User& who) {
    if (!forPerson(who)) return;
    arrange(lib, who);
    for (const auto& [id, at] : played(who)) lib.playedHere[id] = {at, false};
}

bool arrange(Library& lib, const storage::User& who) {
    const std::vector<int> was = std::move(lib.steam);
    lib.steam.clear();
    bool covers = false;
    if (forPerson(who)) {
        const bool show = shown(who);
        for (const Game& g : list()) {
            const romm::Game e = entry(g);
            const auto had = lib.byRomId.find(e.id);
            covers = covers || (had != lib.byRomId.end() &&
                                lib.cards[static_cast<size_t>(had->second)].coverLarge != e.coverLargePath);
            const int card = appendGame(lib, e);
            if (show && here(g)) lib.steam.push_back(card);
        }
    }
    std::stable_sort(lib.steam.begin(), lib.steam.end(), [&](int a, int b) {
        return lib.cards[static_cast<size_t>(a)].sortKey < lib.cards[static_cast<size_t>(b)].sortKey;
    });
    if (lib.steam == was && !covers) return false;
    arrangePlatformTiles(lib);
    return true;
}

void putTile(Library& lib) {
    std::string coverWas;
    for (auto* tiles : {&lib.platformTiles, &lib.hiddenTiles})
        std::erase_if(*tiles, [&](const screens::Tile& t) {
            if (t.slug != kSlug) return false;
            coverWas = t.cover;
            return true;
        });
    if (lib.steam.empty()) return;
    screens::Tile t;
    t.query = kQuery;
    t.slug = kSlug;
    t.title = "Steam";
    t.cards = lib.steam;
    t.counted = static_cast<int>(lib.steam.size());
    t.detail = std::to_string(t.counted) + (t.counted == 1 ? " game" : " games");
    t.fetched = t.total = lib.steam.size();
    for (const int i : lib.steam) {
        t.cover = lib.cards[static_cast<size_t>(i)].cover;   // the small one, as every tile
        if (!t.cover.empty()) break;
    }
    t.coverShape = kCoverShape;
    if (coverWas != t.cover) t.coverWas = coverWas;
    t.coverAsked = true;   // RomM has none for it
    lib.platformTiles.push_back(std::move(t));
}

bool shows(const Library& lib, int id) {
    const auto it = lib.byRomId.find(id);
    return it != lib.byRomId.end() &&
           std::find(lib.steam.begin(), lib.steam.end(), it->second) != lib.steam.end();
}

uint64_t sign(const storage::User& who) {
    if (!shown(who)) return 0;
    std::ostringstream all;
    all << who.id << ' ' << cab::modifiedNs(listPath()) << ' ' << cab::modifiedNs(coversDir());
    for (const Game& g : list()) all << ' ' << here(g);
    return std::hash<std::string>{}(all.str()) | 1;
}

bool canStart(int id, const storage::User& who) {
    if (!owns(id) || !shown(who)) return false;
    const std::vector<Game> games = list();
    return std::any_of(games.begin(), games.end(),
                       [&](const Game& g) { return g.number == numberOf(id) && here(g); });
}

std::map<int, int64_t> played(const storage::User& who) {
    std::map<int, int64_t> out;
    if (!forPerson(who)) return out;
    if (json_object* o = json_object_from_file(playedPath(who).c_str())) {
        if (json_object_is_type(o, json_type_object)) {
            json_object_object_foreach(o, number, at) {
                const int n = std::atoi(number);
                if (n > 0) out[-n] = json_object_get_int64(at);
            }
        }
        json_object_put(o);
    }
    // The session's notes, a game's number and a time on each line.
    const std::vector<uint8_t> bytes = cab::readBytes(notesPath());
    if (bytes.empty()) return out;
    std::istringstream notes(std::string(bytes.begin(), bytes.end()));
    for (std::string line; std::getline(notes, line);) {
        int number = 0;
        long long at = 0;
        if (std::sscanf(line.c_str(), "%d %lld", &number, &at) == 2 && number > 0)
            out[-number] = std::max(out[-number], static_cast<int64_t>(at));
    }
    json_object* o = json_object_new_object();
    for (const auto& [id, when] : out)
        json_object_object_add(o, std::to_string(numberOf(id)).c_str(), json_object_new_int64(when));
    const bool kept = cab::writeBytes(playedPath(who), json_object_to_json_string(o));
    json_object_put(o);
    if (kept) cab::removeFile(notesPath());
    return out;
}

std::vector<int> matching(const Library& lib, const std::string& query) {
    std::vector<int> out;
    if (query.empty() || hiddensystems::hides(lib.hidden, kSlug)) return out;
    const std::string want = lower(query);
    for (const int i : lib.steam)
        if (lower(lib.cards[static_cast<size_t>(i)].title).find(want) != std::string::npos)
            out.push_back(i);
    return out;
}

void forget() {
    for (const std::string& name : cab::listNames(coversDir()))
        cab::removeFile(coversDir() + "/" + name);
    for (const std::string& path : {listPath(), notesPath()}) cab::removeFile(path);
}

}  // namespace steamgames

// ---- The App's side ------------------------------------------------------
// Members of the App (app.h).

// THE GAMES COME AND GO WITH WHAT THEY ARE ON: Steam hidden, shown or removed,
// a drive plugged in or pulled out, the list or a cover that came while the
// console was already up. Looked at once a second, and put on the screen as a
// system hidden or brought back is (setHidden), once nothing is in front of
// the library.
void App::followSteamGames() {
    const Uint64 now = SDL_GetTicks();
    if (now - steamGamesAt < 1000 || !libraryMayChange()) return;
    steamGamesAt = now;
    const storage::User who = storage::currentUser();
    const uint64_t sign = steamgames::sign(who);
    if (sign == steamGamesSign) return;
    steamGamesSign = sign;
    const libraryrefresh::Rows was = homeRows();
    if (!steamgames::arrange(lib, who)) return;
    std::fprintf(stderr, "[steam] %zu game(s) in the Library\n", lib.steam.size());
    if (showPlayable(lib)) keepHomePlace(was);
    orderListsAgain();
    showTilesAgain();
}

// PLAY ON A STEAM GAME hands the screen to Steam with the game's number, once
// it is sure there is a game to start (docs/SETTINGS.md, Steam). Open in Steam
// is the same with `page`: Steam on the game's own page.
void App::startSteamGame(int id, bool page) {
    const auto it = lib.byRomId.find(id);
    if (it == lib.byRomId.end()) return;
    const std::string& name = cards[static_cast<size_t>(it->second)].title;
    // A grow or a removal of Steam's storage is running, as steamPressed.
    if (steamJob.th.joinable()) {
        sound::play(sound::Cue::Edge);
        return;
    }
    if (!steamgames::canStart(id, storage::currentUser())) {
        std::fprintf(stderr, "[steam] %s is not here to start\n", name.c_str());
        menuNotice.say(name + " isn't on a drive that is plugged in", Tone::Problem);
        sound::play(sound::Cue::Edge);
        return;
    }
    startLeaving(Leave::Steam, "Starting " + (page ? "Steam" : name), steamgames::numberOf(id), page);
}
