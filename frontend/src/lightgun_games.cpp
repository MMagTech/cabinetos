// Which home games take a light gun: Batocera's list (lightgun_games.h).

#include "lightgun_games.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <vector>

namespace lightgun {
namespace {

constexpr const char* kListEnv = "CABINETOS_LIGHT_GUN_GAMES";
constexpr const char* kListPath = "/usr/share/cabinetos/light-gun-games.txt";

// Each platform's ids, as the list gives them.
using Lists = std::map<std::string, std::vector<std::string>>;

// Read once, on first use, from whichever thread asks first.
const Lists& lists() {
    static Lists l;
    static std::once_flag once;
    std::call_once(once, [] {
        const char* env = std::getenv(kListEnv);
        const std::string path = env && *env ? env : kListPath;
        std::ifstream in(path);
        if (!in) {
            // Said, because without it every home gun game plays with pads
            // only, which looks like a decision rather than a missing file.
            std::fprintf(stderr, "[lightgun] no list of home gun games at %s; no home game takes a gun\n",
                         path.c_str());
            return;
        }
        size_t n = 0;
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            const size_t sp = line.find(' ');
            if (sp == std::string::npos || sp + 1 >= line.size()) continue;
            l[line.substr(0, sp)].push_back(line.substr(sp + 1));
            ++n;
        }
        std::fprintf(stderr, "[lightgun] %zu home gun games in the list\n", n);
    });
    return l;
}

// A file's name without its extension: "Virtua Cop (USA).chd" is "Virtua Cop
// (USA)". A folder game's name has none.
std::string stem(const std::string& fsName) {
    const size_t dot = fsName.find_last_of('.');
    if (dot == std::string::npos || fsName.size() - dot > 5) return fsName;
    if (fsName.find_first_of(" )]", dot) != std::string::npos) return fsName;
    return fsName.substr(0, dot);
}

bool holds(const std::vector<std::string>& ids, const std::string& name) {
    const std::string n = listName(name);
    if (n.empty()) return false;
    for (const std::string& id : ids)
        if (n.find(id) != std::string::npos) return true;
    return false;
}

bool takesGun(const std::vector<std::string>& ids, const std::string& name,
              const std::string& fsName) {
    return holds(ids, name) || holds(ids, stem(fsName));
}

}  // namespace

std::string listName(const std::string& name) {
    std::string out;
    int round = 0, square = 0;
    for (const char raw : name) {
        const char c = (raw >= 'A' && raw <= 'Z') ? static_cast<char>(raw - 'A' + 'a') : raw;
        if (c == '(') ++round;
        else if (c == ')') round = round > 0 ? round - 1 : 0;
        else if (c == '[') ++square;
        else if (c == ']') square = square > 0 ? square - 1 : 0;
        else if (!round && !square && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')))
            out += c;
    }
    return out;
}

bool homeGame(const std::string& slug, const std::string& name, const std::string& fsName) {
    const Lists& l = lists();
    const auto it = l.find(slug);
    return it != l.end() && takesGun(it->second, name, fsName);
}

int gamesTest() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++failures;
    };
    check(listName("Virtua Cop 2 (USA)") == "virtuacop2" &&
              listName("House of the Dead, The (USA)") == "houseofthedeadthe" &&
              listName("Chaos Control (Europe) (En,Fr,De) [!]") == "chaoscontrol",
          "a name is read as its letters and digits, lower case, brackets left out");
    check(listName("Virtua Cop (Europe) (2S)") == "virtuacop",
          "a digit in brackets is left out too");
    check(listName("\xE3\x83\x87\xE3\x82\xB9\xE3\x82\xAF\xE3\x83\xAA\xE3\x83\xA0\xE3\x82\xBE\xE3\x83\xB3")
              .empty(),
          "a name in Japanese reads as nothing");
    const std::vector<std::string> saturn = {"deathcrimson", "houseofthedead", "virtuacop"};
    check(takesGun(saturn, "Virtua Cop 2", "Virtua Cop 2 (USA).chd"),
          "a game takes a gun when its name holds an id of its system");
    check(takesGun(saturn, "The House of the Dead", "House of the Dead, The (USA).chd"),
          "with an article at either end");
    check(takesGun(saturn,
                   "\xE3\x83\x87\xE3\x82\xB9\xE3\x82\xAF\xE3\x83\xAA\xE3\x83\xA0\xE3\x82\xBE\xE3\x83\xB3",
                   "Death Crimson (Japan).chd"),
          "and by its file's name when RomM names it in another language");
    check(!takesGun(saturn, "Daytona USA", "Daytona USA (USA).chd") &&
              !takesGun(saturn, "", "") && !takesGun({}, "Virtua Cop", "Virtua Cop.chd"),
          "any other game takes none, nor does a platform with no list");
    check(stem("Virtua Cop (USA).chd") == "Virtua Cop (USA)" && stem("Panzer Dragoon") == "Panzer Dragoon" &&
              stem("Dr. Hauzer (Japan)") == "Dr. Hauzer (Japan)",
          "a file's extension is left out, and nothing else");
    return failures;
}

}  // namespace lightgun
