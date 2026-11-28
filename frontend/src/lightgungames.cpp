// Which home games take a light gun (lightgungames.h, #575).

#include "lightgungames.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <vector>

namespace lightgungames {
namespace {

using lightgun::Kind;

// THE LIST'S NAME FOR THE SYSTEM OF EACH CORE the console hands a gun to by
// the list (lightgun::takes), or none.
const char* systemOf(const std::string& core) {
    if (core == "pcsx_rearmed") return "psx";
    if (core == "snes9x") return "snes";
    return nullptr;
}

struct Entry {
    std::string id;
    lightgun::GunGame game;
};

// Each system's games, as the list gives them.
using List = std::map<std::string, std::vector<Entry>>;

// The list's word for a gun. A gun the console has no device for (the
// home computers' are not in it) is no gun here.
Kind kindOf(const std::string& word) {
    if (word == "gun") return Kind::Gun;
    if (word == "justifier") return Kind::Justifier;
    if (word == "macsrifle") return Kind::MacsRifle;
    return Kind::None;
}

// "<system> <id> <gun> [<key>=<value> ...]" per line (tools/light-gun-games.py).
void parse(std::istream& in, List& list) {
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream words(line);
        std::string system, id, gun;
        if (!(words >> system >> id >> gun)) continue;
        Entry e{id, {kindOf(gun), false}};
        for (std::string word; words >> word;)
            if (word == "reversedbuttons=true") e.game.reversed = true;
        if (e.game.kind != Kind::None) list[system].push_back(e);
    }
}

List gList;
std::once_flag gLoaded;

void load() {
    const char* env = std::getenv("CABINETOS_LIGHT_GUN_GAMES");
    const std::string path = env && *env ? env : "/usr/share/cabinetos/light-gun-games.txt";
    std::ifstream in(path);
    if (!in) {
        // Said, because without it no home game gets a gun, which looks like
        // a fault in the gun rather than a missing file.
        std::fprintf(stderr, "[lightgun] no list of home light-gun games at %s; no home game gets a gun\n",
                     path.c_str());
        return;
    }
    parse(in, gList);
    size_t games = 0;
    for (const auto& kv : gList) games += kv.second.size();
    std::fprintf(stderr, "[lightgun] %zu home light-gun games in the list\n", games);
}

// HOW WELL AN ENTRY FITS A NAME, already indexed: an id equal to the name
// before any it only holds, and of those the longest, so "Mighty Hits
// Special" is mightyhitsspecial and not mightyhits. 0 for no fit.
size_t fit(const Entry& e, const std::string& name) {
    if (name.empty() || e.id.empty()) return 0;
    if (name == e.id) return name.size() + 1000;
    return name.find(e.id) != std::string::npos ? e.id.size() : 0;
}

// The best entry of `system` for either name, or none.
const Entry* bestIn(const List& list, const char* system, const std::string& title,
                    const std::string& fileStem) {
    const auto it = system ? list.find(system) : list.end();
    if (it == list.end()) return nullptr;
    const std::string names[2] = {indexed(title), indexed(fileStem)};
    const Entry* best = nullptr;
    size_t bestFit = 0;
    for (const Entry& e : it->second)
        for (const std::string& name : names)
            if (const size_t f = fit(e, name); f > bestFit) {
                best = &e;
                bestFit = f;
            }
    return best;
}

const char* kindName(Kind kind) {
    return kind == Kind::Justifier   ? "Justifier"
           : kind == Kind::MacsRifle ? "M.A.C.S. rifle"
           : kind == Kind::Gun       ? "its system's gun"
                                     : "none";
}

}  // namespace

std::string indexed(const std::string& name) {
    std::string out;
    int round = 0, square = 0;
    for (const char ch : name) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c == '(') ++round;
        else if (c == ')') round -= round > 0;
        else if (c == '[') ++square;
        else if (c == ']') square -= square > 0;
        else if (!round && !square) {
            if (c >= 'A' && c <= 'Z') out += static_cast<char>(c - 'A' + 'a');
            else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += static_cast<char>(c);
        }
    }
    return out;
}

lightgun::GunGame find(const std::string& core, const std::string& title,
                       const std::string& fileStem) {
    const char* system = systemOf(core);
    if (!system) return {};
    std::call_once(gLoaded, load);
    const Entry* e = bestIn(gList, system, title, fileStem);
    if (!e) return {};
    std::fprintf(stderr, "[lightgun] %s: a light-gun game by the list (%s %s), %s%s\n",
                 (title.empty() ? fileStem : title).c_str(), system, e->id.c_str(),
                 kindName(e->game.kind),
                 e->game.reversed ? ", its buttons the other way round" : "");
    return e->game;
}

int test() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++failures;
    };

    check(indexed("Time Crisis: Project Titan (USA) [!]") == "timecrisisprojecttitan" &&
              indexed("Lethal Enforcers I & II (Europe) (En,Fr,De)") == "lethalenforcersiii" &&
              indexed("Point Blank 2 (Disc 1) ((nested))") == "pointblank2" && indexed("") == "",
          "a name is its letters and digits in lower case, with what is in brackets left out");

    List list;
    std::istringstream text(
        "# a comment\n"
        "psx timecrisis gun\n"
        "psx timecrisisprojecttitan gun\n"
        "psx lethalenforcers justifier\n"
        "psx mightyhits gun\n"
        "psx mightyhitsspecial justifier\n"
        "psx moorhuhn phaser\n"
        "psx\n"
        "snes lethalenforcers justifier\n"
        "snes operationthunderbolt gun reversedbuttons=true\n"
        "snes macsbasicriflemarksmanship macsrifle\n");
    parse(text, list);
    auto kind = [&](const char* system, const char* title, const char* file) {
        const Entry* e = bestIn(list, system, title, file);
        return e ? e->game.kind : Kind::None;
    };
    check(kind("psx", "Time Crisis", "") == Kind::Gun &&
              kind("psx", "", "Time Crisis (USA)") == Kind::Gun &&
              kind("psx", "Lethal Enforcers I & II", "Lethal Enforcers I & II (USA)") ==
                  Kind::Justifier,
          "a game is found by RomM's name or by its file's");
    check(kind("psx", "Mighty Hits Special", "") == Kind::Justifier &&
              kind("psx", "Mighty Hits", "") == Kind::Gun &&
              kind("psx", "Time Crisis: Project Titan", "") == Kind::Gun,
          "the id equal to the name, or the longest it holds, is the game");
    check(kind("psx", "Crash Bandicoot", "Crash Bandicoot (USA)") == Kind::None &&
              kind("psx", "Moorhuhn", "") == Kind::None && kind(nullptr, "Time Crisis", "") == Kind::None,
          "a game not on the list, one with a gun the console has no device for, and a core with "
          "no list get none");
    check(list["snes"].size() == 3 && list["psx"].size() == 5,
          "each system's games are its own, and a line short of a gun is passed over");
    {
        const Entry* thunder = bestIn(list, "snes", "Operation Thunderbolt", "");
        const Entry* lethal = bestIn(list, "snes", "Lethal Enforcers", "");
        check(thunder && thunder->game.reversed && lethal && !lethal->game.reversed &&
                  lethal->game.kind == Kind::Justifier &&
                  kind("snes", "M.A.C.S. Basic Rifle Marksmanship", "") == Kind::MacsRifle,
              "a game's reversed buttons and the M.A.C.S. rifle are read, and only where the "
              "list says");
    }
    check(systemOf("pcsx_rearmed") && std::string(systemOf("pcsx_rearmed")) == "psx" &&
              systemOf("snes9x") && std::string(systemOf("snes9x")) == "snes" &&
              !systemOf("fbneo_libretro") && !systemOf("swanstation"),
          "PCSX ReARMed reads the PlayStation's games and Snes9x the SNES's; arcade emulators "
          "read no home list");

    // THE SHIPPED LIST, where the test runs from frontend/ as CI runs it.
    if (std::ifstream shipped("data/light-gun-games.txt"); shipped) {
        List real;
        parse(shipped, real);
        auto in = [&](const char* title, const char* file) {
            const Entry* e = bestIn(real, "psx", title, file);
            return e ? e->game.kind : Kind::None;
        };
        auto snes = [&](const char* title, const char* file) {
            const Entry* e = bestIn(real, "snes", title, file);
            return e ? e->game : lightgun::GunGame{};
        };
        check(in("Time Crisis", "Time Crisis (USA)") == Kind::Gun &&
                  in("Time Crisis: Project Titan", "") == Kind::Gun &&
                  in("Elemental Gearbolt", "") == Kind::Gun &&
                  in("Point Blank 3", "") == Kind::Gun,
              "in the shipped list, Time Crisis, Project Titan, Elemental Gearbolt and Point "
              "Blank 3 take the GunCon");
        check(in("Area 51", "") == Kind::Justifier && in("Crypt Killer", "") == Kind::Justifier &&
                  in("", "Lethal Enforcers I & II (USA)") == Kind::Justifier,
              "and Area 51, Crypt Killer and Lethal Enforcers I & II the Konami gun");
        check(in("Crash Bandicoot", "Crash Bandicoot (USA)") == Kind::None,
              "and Crash Bandicoot no gun");
        check(snes("Super Scope 6", "Super Scope 6 (USA)").kind == Kind::Gun &&
                  snes("Metal Combat: Falcon's Revenge", "").kind == Kind::Gun &&
                  snes("Yoshi's Safari", "Yoshi's Safari (USA)").kind == Kind::Gun &&
                  snes("", "Bazooka Blitzkrieg (USA)").kind == Kind::Gun &&
                  !snes("Battle Clash", "").reversed,
              "in the shipped list, Super Scope 6, Metal Combat, Yoshi's Safari, Bazooka "
              "Blitzkrieg and Battle Clash take the Super Scope");
        check(snes("Operation Thunderbolt", "").reversed &&
                  snes("T2: The Arcade Game", "").reversed &&
                  snes("Lethal Enforcers", "").kind == Kind::Justifier &&
                  snes("Super Mario World", "Super Mario World (USA)").kind == Kind::None,
              "Operation Thunderbolt and T2 with its buttons the other way round, Lethal "
              "Enforcers the Justifier, and Super Mario World no gun");
    } else {
        std::printf("  --    the shipped list is not at data/light-gun-games.txt from here\n");
    }

    std::printf("%s\n", failures ? "light-gun games test FAILED" : "light-gun games test passed");
    return failures ? 1 : 0;
}

}  // namespace lightgungames
