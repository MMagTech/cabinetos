// Which home games take a light gun, by what their files hold (lightgun_games.h, #575).

#include "lightgun_games.h"

#include "codecache.h"
#include "disc.h"
#include "fileio.h"
#include "romfile.h"

#include <libchdr/chd.h>
#include <sigil.h>
#include <sys/stat.h>
#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <initializer_list>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>
#include <unistd.h>

namespace lightgun {
namespace {

constexpr const char* kListEnv = "CABINETOS_LIGHT_GUN_GAMES";
constexpr const char* kListPath = "/usr/share/cabinetos/light-gun-games.txt";
// No cartridge of the four systems is larger (an SNES game's 6 MB is the
// most): a bigger file is not read whole.
constexpr int64_t kCartridgeMax = 16 << 20;
constexpr size_t kSector = 2048;
constexpr int64_t kRawFrame = 2352;

struct List {
    std::map<std::string, HomeGame> games;  // by "<slug> <kind>:<value>"
    // Each system's data track lengths, so a disc whose first track has none
    // of them is never read for its CRC.
    std::map<std::string, std::set<int64_t>> trackBytes;
    std::set<std::string> slugs;
};

// "<slug> <kind>:<value> <gun> <options> <name>" per line (tools/light-gun-games.py).
void parse(std::istream& in, List& l) {
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream words(line);
        std::string slug, key, gun, options, name;
        if (!(words >> slug >> key >> gun >> options)) continue;
        std::getline(words, name);
        name.erase(0, name.find_first_not_of(' '));
        l.games[slug + " " + key] = HomeGame{gun, options == "-" ? "" : options, name};
        l.slugs.insert(slug);
        if (key.rfind("track:", 0) == 0) l.trackBytes[slug].insert(std::atoll(key.c_str() + 6));
    }
}

const List& list() {
    static List l;
    static std::once_flag once;
    std::call_once(once, [] {
        const char* env = std::getenv(kListEnv);
        const std::string path = env && *env ? env : kListPath;
        std::ifstream in(path);
        if (!in) {
            // Said, because without it no home game gets a gun, which looks
            // like a fault in the gun rather than a missing file.
            std::fprintf(stderr, "[lightgun] no list of home light-gun games at %s; no home game gets a gun\n",
                         path.c_str());
            return;
        }
        parse(in, l);
        std::fprintf(stderr, "[lightgun] %zu fingerprints of home light-gun games in the list\n",
                     l.games.size());
    });
    return l;
}

bool cartridgeSystem(const std::string& slug) {
    return slug == "nes" || slug == "snes" || slug == "genesis" || slug == "sms";
}

bool sega(const std::string& slug) { return slug == "segacd" || slug == "saturn" || slug == "dc"; }

bool endsWith(const std::string& s, const char* suffix) {
    const size_t n = std::strlen(suffix);
    if (s.size() < n) return false;
    for (size_t i = 0; i < n; ++i)
        if (std::tolower(static_cast<unsigned char>(s[s.size() - n + i])) != suffix[i]) return false;
    return true;
}

std::string folderOf(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? "." : path.substr(0, slash);
}

std::string fileOf(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

int64_t sizeOf(const std::string& path) {
    struct stat st;
    return ::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) ? st.st_size : -1;
}

bool isFolder(const std::string& path) {
    struct stat st;
    return ::stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

std::string hex8(uint32_t v) {
    char out[9];
    std::snprintf(out, sizeof out, "%08x", v);
    return out;
}

// A GAME ON SEVERAL DISCS is known by its first: the first disc the console's
// .m3u names (disc.h).
std::string firstDisc(const std::string& path) {
    if (!endsWith(path, ".m3u")) return path;
    const std::vector<uint8_t> text = cab::readBytes(path);
    const std::vector<std::string> discs = disc::readList(std::string(text.begin(), text.end()));
    return discs.empty() ? path : folderOf(path) + "/" + discs.front();
}

// A CARTRIDGE'S ROM, read out of its archive when the console handed its
// emulator the archive as it was (romfile.h): the largest member.
std::vector<uint8_t> cartridge(const std::string& path) {
    const int64_t size = sizeOf(path);
    if (size <= 0 || size > kCartridgeMax) return {};
    std::vector<uint8_t> bytes = cab::readBytes(path);
    if (!romfile::isContainer(romfile::sniff(bytes))) return bytes;
    std::vector<romfile::Member> members;
    std::string err;
    if (!romfile::extractAll(bytes, &members, &err)) return {};
    auto largest = std::max_element(members.begin(), members.end(),
                                    [](const romfile::Member& a, const romfile::Member& b) {
                                        return a.bytes.size() < b.bytes.size();
                                    });
    if (largest == members.end() || static_cast<int64_t>(largest->bytes.size()) > kCartridgeMax) return {};
    return std::move(largest->bytes);
}

// ---- A disc's product code

// What Sigil reads off a PlayStation's, a PS2's, a Dreamcast's or a PS3's
// disc, from the disc alone: never guessed from the file's name.
std::string sigilCode(sigil_platform platform, const std::string& path) {
    sigil_options opts{};
    opts.struct_version = SIGIL_OPTIONS_V1;
    opts.flags = 0;
    sigil_result r{};
    r.struct_version = SIGIL_RESULT_V4;
    if (sigil_extract_from_path(path.c_str(), platform, &opts, &r) != SIGIL_OK ||
        r.source != SIGIL_SOURCE_BINARY)
        return {};
    return r.title_id;
}

// A PS3 PACKAGE'S TITLE ID, from the content ID its clear header holds at
// 0x30: "UP0001-NPUB30760_00-...", whose characters 7 to 15 are the title.
std::string packageTitle(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    char head[0x54];
    if (!in.read(head, sizeof head) || std::memcmp(head, "\x7FPKG", 4) != 0) return {};
    std::string title(head + 0x30 + 7, 9);
    for (const char c : title)
        if (!std::isalnum(static_cast<unsigned char>(c))) return {};
    return title;
}

// A PS3 game: a disc's folder or image, read by Sigil, or a package, or a
// folder of packages, the largest of which is the game.
std::string ps3Code(const std::string& path) {
    if (endsWith(path, ".pkg")) return packageTitle(path);
    if (!isFolder(path)) return sigilCode(SIGIL_PLATFORM_PS3, path);
    if (std::string code = sigilCode(SIGIL_PLATFORM_PS3, path); !code.empty()) return code;
    std::string largest;
    int64_t most = -1;
    if (DIR* d = ::opendir(path.c_str())) {
        while (const dirent* e = ::readdir(d)) {
            const std::string name = e->d_name;
            if (!endsWith(name, ".pkg")) continue;
            if (const int64_t n = sizeOf(path + "/" + name); n > most) {
                most = n;
                largest = path + "/" + name;
            }
        }
        ::closedir(d);
    }
    return largest.empty() ? std::string() : packageTitle(largest);
}

struct CueTrack {
    std::string file;   // the track's file, beside the sheet
    int64_t start = 0;  // where the track starts in it, in bytes
    int64_t bytes = -1; // its length; -1 to the file's end
    bool audio = false;
};

int64_t msf(const std::string& t) {
    int m = 0, s = 0, f = 0;
    return std::sscanf(t.c_str(), "%d:%d:%d", &m, &s, &f) == 3 ? (int64_t(m) * 60 + s) * 75 + f : -1;
}

// A SHEET'S FIRST TRACK, as Redump cuts it: from its INDEX 01 to the next
// track's first index in the same file, or to the file's end. A .cue only;
// false for a sheet that names no file.
bool cueFirstTrack(const std::string& cue, CueTrack* out) {
    std::ifstream in(cue);
    std::string line, file;
    int track = 0;
    int64_t start = -1;
    bool audio = false;
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::string word;
        words >> word;
        if (word == "FILE") {
            const size_t a = line.find('"'), b = line.rfind('"');
            const std::string named = a != std::string::npos && b > a
                                          ? line.substr(a + 1, b - a - 1)
                                          : (words >> word ? word : std::string());
            if (track) break;  // track 1's file is over
            file = named;
        } else if (word == "TRACK") {
            std::string number, mode;
            words >> number >> mode;
            if (track) {
                // The next track in the same file: track 1 ends at its first index.
                while (std::getline(in, line)) {
                    std::istringstream w(line);
                    std::string k, n, at;
                    w >> k >> n >> at;
                    if (k == "INDEX" && start >= 0) {
                        out->bytes = (msf(at) - start) * kRawFrame;
                        break;
                    }
                    if (k == "FILE" || k == "TRACK") break;
                }
                break;
            }
            track = std::atoi(number.c_str());
            audio = mode == "AUDIO";
        } else if (word == "INDEX" && track && start < 0) {
            std::string n, at;
            words >> n >> at;
            if (n == "01") start = msf(at);
        }
    }
    if (file.empty() || start < 0) return false;
    out->file = file.find('/') == 0 ? file : folderOf(cue) + "/" + file;
    out->start = start * kRawFrame;
    out->audio = audio;
    if (out->bytes < 0) out->bytes = sizeOf(out->file) - out->start;
    return out->bytes > 0;
}

// A SATURN'S OR A SEGA CD's FIRST DATA SECTOR, its 2048 bytes, from a CHD, a
// sheet's first track or a disc image, raw or not (Sigil's own readers).
bool firstSector(const std::string& path, uint8_t out[kSector]) {
    std::string file = path;
    if (endsWith(path, ".cue")) {
        CueTrack t;
        if (!cueFirstTrack(path, &t)) return false;
        file = t.file;
    }
    sigil_io* io = endsWith(file, ".chd") ? sigil_io_open_chd(file.c_str()) : sigil_io_open_raw_cd(file.c_str());
    if (!io) return false;
    const int got = io->read(io->ctx, 0, out, kSector);
    sigil_io_close(io);
    return got == static_cast<int>(kSector);
}

std::string productCode(const std::string& slug, const std::string& path) {
    if (slug == "psx") return sigilCode(SIGIL_PLATFORM_PSX, path);
    if (slug == "ps2") return sigilCode(SIGIL_PLATFORM_PS2, path);
    if (slug == "dc") return sigilCode(SIGIL_PLATFORM_DREAMCAST, path);
    if (slug == "ps3") return ps3Code(path);
    if (slug == "saturn" || slug == "segacd") {
        uint8_t sector[kSector];
        return firstSector(path, sector) ? segaDiscCode(slug, sector, kSector) : std::string();
    }
    return {};
}

// ---- A CD's data track

struct Track {
    std::string file;
    bool chd = false;
    int64_t start = 0;  // in the file, in bytes; in a CHD, in frames
    int64_t bytes = 0;
};

// THE FIRST TRACK OF A CD, as Redump counts it, its raw 2352-byte frames:
// from a CHD's own track list, a sheet, or a disc image of one track.
bool firstTrack(const std::string& path, Track* t) {
    if (endsWith(path, ".chd")) {
        chd_file* chd = nullptr;
        if (chd_open(path.c_str(), CHD_OPEN_READ, nullptr, &chd) != CHDERR_NONE) return false;
        char meta[256] = {};
        uint32_t len = 0, tag = 0;
        uint8_t flags = 0;
        const bool found =
            chd_get_metadata(chd, CDROM_TRACK_METADATA2_TAG, 0, meta, sizeof meta - 1, &len, &tag, &flags) ==
                CHDERR_NONE ||
            chd_get_metadata(chd, CDROM_TRACK_METADATA_TAG, 0, meta, sizeof meta - 1, &len, &tag, &flags) ==
                CHDERR_NONE;
        chd_close(chd);
        if (!found) return false;
        meta[std::min<uint32_t>(len, sizeof meta - 1)] = '\0';
        const std::string m = meta;
        auto field = [&](const char* name) {
            const size_t at = m.find(name);
            if (at == std::string::npos) return std::string();
            const size_t from = at + std::strlen(name);
            return m.substr(from, m.find(' ', from) - from);
        };
        if (field("TYPE:") == "AUDIO") return false;
        const int64_t frames = std::atoll(field("FRAMES:").c_str());
        // A pregap the CHD keeps in the track ("PGTYPE:V..."), which Redump's
        // first track never has.
        const int64_t pregap = field("PGTYPE:").rfind("V", 0) == 0 ? std::atoll(field("PREGAP:").c_str()) : 0;
        t->file = path;
        t->chd = true;
        t->start = pregap;
        t->bytes = (frames - pregap) * kRawFrame;
        return t->bytes > 0;
    }
    if (endsWith(path, ".cue")) {
        CueTrack c;
        if (!cueFirstTrack(path, &c) || c.audio) return false;
        t->file = c.file;
        t->start = c.start;
        t->bytes = c.bytes;
        return true;
    }
    t->file = path;
    t->bytes = sizeOf(path);
    return t->bytes > 0 && t->bytes % kRawFrame == 0;
}

// The CRC32 of `frames` frames of a CHD from `first`: each of its hunks read
// once, the 2352 bytes of each frame taken from its 2448.
bool chdFramesCrc(const std::string& path, int64_t first, int64_t frames, uint32_t* out) {
    chd_file* chd = nullptr;
    if (chd_open(path.c_str(), CHD_OPEN_READ, nullptr, &chd) != CHDERR_NONE) return false;
    const chd_header* h = chd_get_header(chd);
    if (!h || h->unitbytes < kRawFrame || h->hunkbytes < h->unitbytes) {
        chd_close(chd);
        return false;
    }
    const int64_t perHunk = h->hunkbytes / h->unitbytes;
    std::vector<uint8_t> hunk(h->hunkbytes);
    uLong crc = ::crc32(0L, Z_NULL, 0);
    int64_t loaded = -1;
    bool ok = true;
    for (int64_t f = first; f < first + frames && ok; ++f) {
        const int64_t n = f / perHunk;
        if (n != loaded) {
            ok = chd_read(chd, static_cast<uint32_t>(n), hunk.data()) == CHDERR_NONE;
            loaded = n;
        }
        if (ok) crc = ::crc32(crc, hunk.data() + (f % perHunk) * h->unitbytes, kRawFrame);
    }
    chd_close(chd);
    *out = static_cast<uint32_t>(crc);
    return ok;
}

// A CHD's track decompressed on several threads at once, each its own part,
// the parts' CRCs joined in order: what makes a whole CD's track a second or
// two rather than ten on the reference console.
bool chdTrackCrc(const Track& t, uint32_t* out) {
    const int64_t frames = t.bytes / kRawFrame;
    const int64_t parts = std::clamp<int64_t>(std::thread::hardware_concurrency(), 1, 8);
    const int64_t each = (frames + parts - 1) / parts;
    std::vector<uint32_t> crcs(parts);
    std::vector<char> oks(parts, 0);
    std::vector<std::thread> threads;
    for (int64_t p = 0; p < parts; ++p) {
        const int64_t from = p * each, n = std::min(each, frames - from);
        threads.emplace_back([&, p, from, n] {
            oks[p] = n <= 0 || chdFramesCrc(t.file, t.start + from, n, &crcs[p]);
        });
    }
    for (std::thread& th : threads) th.join();
    uLong crc = ::crc32(0L, Z_NULL, 0);
    for (int64_t p = 0; p < parts; ++p) {
        if (!oks[p]) return false;
        const int64_t n = std::min(each, frames - p * each);
        if (n > 0) crc = ::crc32_combine(crc, crcs[p], static_cast<z_off_t>(n * kRawFrame));
    }
    *out = static_cast<uint32_t>(crc);
    return true;
}

bool fileRangeCrc(const Track& t, uint32_t* out) {
    std::ifstream in(t.file, std::ios::binary);
    if (!in.seekg(t.start)) return false;
    std::vector<char> buf(1 << 20);
    uLong crc = ::crc32(0L, Z_NULL, 0);
    for (int64_t left = t.bytes; left > 0;) {
        const int64_t n = std::min<int64_t>(left, static_cast<int64_t>(buf.size()));
        if (!in.read(buf.data(), n)) return false;
        crc = ::crc32(crc, reinterpret_cast<const Bytef*>(buf.data()), static_cast<uInt>(n));
        left -= n;
    }
    *out = static_cast<uint32_t>(crc);
    return true;
}

cab::CodeCache& rememberedTracks() {
    static cab::CodeCache cache("light-gun-tracks.txt");
    return cache;
}

// "track:<bytes>:<crc>" for a CD whose first track is as long as a gun game's
// of its system; empty for any other, which is never read further. A CHD's is
// remembered by the game's RomM id with its length, so it is decompressed
// once.
std::string trackKey(const std::string& path, int romId, const std::set<int64_t>& listedBytes) {
    Track t;
    if (!firstTrack(path, &t) || !listedBytes.count(t.bytes)) return {};
    const std::string prefix = "track:" + std::to_string(t.bytes) + ":";
    if (t.chd && romId > 0) {
        bool known = false;
        const std::string was = rememberedTracks().remembered(romId, &known);
        if (known && was.rfind(prefix, 0) == 0) return was;
    }
    uint32_t crc = 0;
    if (!(t.chd ? chdTrackCrc(t, &crc) : fileRangeCrc(t, &crc))) return {};
    const std::string key = prefix + hex8(crc);
    if (t.chd && romId > 0) rememberedTracks().remember(romId, key);
    return key;
}

// Pieces laid end to end, for the test's files.
std::vector<uint8_t> joined(std::initializer_list<const std::vector<uint8_t>*> parts) {
    size_t n = 0;
    for (const std::vector<uint8_t>* p : parts) n += p->size();
    std::vector<uint8_t> out(n);
    size_t at = 0;
    for (const std::vector<uint8_t>* p : parts) {
        if (!p->empty()) std::memcpy(out.data() + at, p->data(), p->size());
        at += p->size();
    }
    return out;
}

}  // namespace

bool HomeGame::option(const std::string& keyValue) const {
    std::istringstream all(options);
    for (std::string one; std::getline(all, one, ',');)
        if (one == keyValue) return true;
    return false;
}

std::string serialKey(const std::string& platformSlug, const std::string& code) {
    std::string key;
    for (const char c : code)
        if (std::isalnum(static_cast<unsigned char>(c)))
            key += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return sega(platformSlug) && key.rfind("MK", 0) == 0 ? key.substr(2) : key;
}

uint32_t cartridgeCrc(const std::string& platformSlug, const std::vector<uint8_t>& rom) {
    const uint8_t* p = rom.data();
    const size_t n = rom.size();
    size_t skip = 0;
    if (platformSlug == "nes") {
        if (n >= 16 && std::memcmp(p, "NES\x1A", 4) == 0) skip = 16 + ((p[6] & 0x04) ? 512 : 0);
    } else if (platformSlug == "snes") {
        if (n % 1024 == 512) skip = 512;
    } else if (platformSlug == "sms") {
        if (n % 16384 == 512) skip = 512;
    } else if (platformSlug == "genesis" && n > 512 && (n - 512) % 16384 == 0 && p[8] == 0xAA &&
               p[9] == 0xBB) {
        // AN .SMD: a 512-byte header, then blocks of 16 KB, each the odd
        // bytes of its part of the ROM and then the even.
        std::vector<uint8_t> rom2(n - 512);
        for (size_t b = 0; b < rom2.size(); b += 16384)
            for (size_t i = 0; i < 8192; ++i) {
                rom2[b + 2 * i + 1] = p[512 + b + i];
                rom2[b + 2 * i] = p[512 + b + 8192 + i];
            }
        return static_cast<uint32_t>(::crc32(0L, rom2.data(), static_cast<uInt>(rom2.size())));
    }
    if (skip >= n) return 0;
    return static_cast<uint32_t>(::crc32(0L, p + skip, static_cast<uInt>(n - skip)));
}

std::string segaDiscCode(const std::string& platformSlug, const uint8_t* sector, size_t size) {
    auto text = [&](size_t at, size_t n) {
        std::string s(reinterpret_cast<const char*>(sector + at), n);
        for (char& c : s)
            if (!std::isprint(static_cast<unsigned char>(c))) c = ' ';
        s.erase(s.find_last_not_of(' ') + 1);
        s.erase(0, s.find_first_not_of(' '));
        return s;
    };
    if (platformSlug == "saturn") {
        // Its header at the disc's start: the product number at 0x20.
        if (size < 0x40 || std::memcmp(sector, "SEGA SEGASATURN ", 16) != 0) return {};
        return text(0x20, 10);
    }
    if (platformSlug == "segacd") {
        // A Mega Drive's header at 0x100, "GM T-111055 -00" at 0x180: the
        // kind, the code and its version, which may run past the field.
        if (size < 0x190 || (std::memcmp(sector, "SEGADISCSYSTEM", 14) != 0 &&
                             std::memcmp(sector, "SEGABOOTDISC", 12) != 0))
            return {};
        std::string f = text(0x180, 16);
        if (f.size() > 3 && f[2] == ' ') f = f.substr(3);
        f = f.substr(0, f.find(' '));
        const size_t dash = f.rfind('-');
        if (dash != std::string::npos && dash + 3 == f.size() && f.find('-') < dash &&
            std::isdigit(static_cast<unsigned char>(f[dash + 1])) &&
            std::isdigit(static_cast<unsigned char>(f[dash + 2])))
            f = f.substr(0, dash);
        return f;
    }
    return {};
}

HomeGame homeGame(const std::string& platformSlug, const std::string& path, int romId) {
    const List& l = list();
    if (path.empty() || !l.slugs.count(platformSlug)) return {};
    const auto began = std::chrono::steady_clock::now();
    const std::string file = firstDisc(path);
    std::string read;
    const HomeGame* found = nullptr;
    auto ask = [&](const std::string& key) {
        read += (read.empty() ? "" : ", ") + key;
        const auto it = l.games.find(platformSlug + " " + key);
        if (it != l.games.end()) found = &it->second;
    };
    if (cartridgeSystem(platformSlug)) {
        if (const std::vector<uint8_t> rom = cartridge(file); !rom.empty())
            ask("crc:" + hex8(cartridgeCrc(platformSlug, rom)));
    } else {
        if (const std::string code = productCode(platformSlug, file); !code.empty())
            ask("serial:" + serialKey(platformSlug, code));
        if (const auto sizes = l.trackBytes.find(platformSlug); !found && sizes != l.trackBytes.end())
            if (const std::string key = trackKey(file, romId, sizes->second); !key.empty()) ask(key);
    }
    const long ms = static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                          std::chrono::steady_clock::now() - began)
                                          .count());
    std::fprintf(stderr, "[lightgun] %s: %s, %s (%ld ms)\n", fileOf(file).c_str(),
                 read.empty() ? "nothing read" : read.c_str(),
                 found ? ("a light-gun game by the list, " + found->name + ", its gun " + found->gun).c_str()
                       : "not on the list",
                 ms);
    return found ? *found : HomeGame{};
}

int gamesTest() {
    int failures = 0;
    auto check = [&](bool ok, const std::string& what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
        if (!ok) ++failures;
    };

    // ---- The list
    List l;
    std::istringstream text(
        "# a comment\n"
        "nes crc:24598791 gun - Duck Hunt (World)\n"
        "snes crc:3042b049 gun reversedbuttons=true Operation Thunderbolt (USA)\n"
        "psx serial:SLUS00164 justifier - Area 51 (USA)\n"
        "segacd track:242677008:662784f2 gun - Mad Dog McCree (USA)\n"
        "ps2 serial:SLUS20784 gun gun1port=2,other=1 Endgame (USA)\n"
        "short line\n");
    parse(text, l);
    check(l.games.size() == 5 && l.slugs.size() == 5, "the list's lines are read, a comment and a short line passed over");
    {
        const auto it = l.games.find("snes crc:3042b049");
        check(it != l.games.end() && it->second.gun == "gun" && it->second.option("reversedbuttons=true") &&
                  it->second.name == "Operation Thunderbolt (USA)",
              "a game's gun, its options and its release's name are kept");
        const auto e = l.games.find("ps2 serial:SLUS20784");
        check(e != l.games.end() && e->second.option("gun1port=2") && e->second.option("other=1") &&
                  !e->second.option("gun1port=1"),
              "options are told apart one by one");
        check(l.games.at("psx serial:SLUS00164").gun == "justifier" &&
                  l.games.at("nes crc:24598791").options.empty(),
              "a named gun is read, and \"-\" is no options");
        check(l.trackBytes["segacd"].count(242677008) == 1 && l.trackBytes["psx"].empty(),
              "a system's data track lengths are known, to read no other track");
    }

    // ---- Product codes
    check(serialKey("psx", "SLUS-00164") == "SLUS00164" && serialKey("ps2", "slus_202.19") == "SLUS20219" &&
              serialKey("ps3", "BLUS30528") == "BLUS30528",
          "a PlayStation's code is its letters and digits in upper case");
    check(serialKey("saturn", "MK-81015") == "81015" && serialKey("dc", "MK-5116050") == "5116050" &&
              serialKey("segacd", "T-111055") == "T111055" && serialKey("psx", "MKSL-00001") == "MKSL00001",
          "a Sega disc's leading MK is left out, and only on a Sega disc");
    {
        uint8_t s[kSector];
        std::memset(s, ' ', sizeof s);
        std::memcpy(s, "SEGA SEGASATURN SEGA ENTERPRISESMK-81015  V1.004", 48);
        check(segaDiscCode("saturn", s, sizeof s) == "MK-81015", "a Saturn's product number at 0x20");
        check(segaDiscCode("segacd", s, sizeof s).empty(), "and no Sega CD code in a Saturn's sector");
        std::memset(s, ' ', sizeof s);
        std::memcpy(s, "SEGADISCSYSTEM  CRIMEPATROL", 27);
        std::memcpy(s + 0x180, "GM T-111055 -00 JMG", 19);
        check(segaDiscCode("segacd", s, sizeof s) == "T-111055", "a Sega CD's code with its version left off");
        std::memcpy(s + 0x180, "GM T-162055-00  JG ", 19);
        check(segaDiscCode("segacd", s, sizeof s) == "T-162055", "and with its version written on");
        std::memcpy(s + 0x180, "GM MK-4407      J  ", 19);
        check(segaDiscCode("segacd", s, sizeof s) == "MK-4407", "and one with no version");
        s[0] = 'X';
        check(segaDiscCode("segacd", s, sizeof s).empty(), "a sector that is no Sega CD's holds no code");
    }

    // ---- Cartridges
    {
        std::vector<uint8_t> rom(24576);
        for (size_t i = 0; i < rom.size(); ++i) rom[i] = static_cast<uint8_t>(i * 7 + 3);
        const uint32_t plain = static_cast<uint32_t>(::crc32(0L, rom.data(), static_cast<uInt>(rom.size())));
        const std::vector<uint8_t> header = {'N', 'E', 'S', 0x1A, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        std::vector<uint8_t> nes2 = header, withTrainer = header;
        nes2[7] = 0x08;  // another copy's NES 2.0 header
        withTrainer[6] = 0x04;
        const std::vector<uint8_t> trainer(512, 0xEE), copier(512, 0);
        const std::vector<uint8_t> ines = joined({&header, &rom}), other = joined({&nes2, &rom});
        check(cartridgeCrc("nes", ines) == plain && cartridgeCrc("nes", other) == plain &&
                  cartridgeCrc("nes", joined({&withTrainer, &trainer, &rom})) == plain &&
                  cartridgeCrc("nes", rom) == plain,
              "an NES ROM is known without its header, whichever header, and without a trainer");
        check(cartridgeCrc("snes", rom) == plain && cartridgeCrc("snes", joined({&copier, &rom})) == plain,
              "an SNES ROM with or without a copier's 512 bytes");
        const std::vector<uint8_t> sms(32768, 0x11), smsHeader = joined({&copier, &sms});
        check(cartridgeCrc("sms", smsHeader) == cartridgeCrc("sms", sms), "a Master System ROM's 512-byte header");
        std::vector<uint8_t> md(32768);
        for (size_t i = 0; i < md.size(); ++i) md[i] = static_cast<uint8_t>(i * 13 + i / 256);
        std::vector<uint8_t> smd(512, 0);
        smd[8] = 0xAA;
        smd[9] = 0xBB;
        for (size_t b = 0; b < md.size(); b += 16384) {
            for (size_t i = 0; i < 8192; ++i) smd.push_back(md[b + 2 * i + 1]);
            for (size_t i = 0; i < 8192; ++i) smd.push_back(md[b + 2 * i]);
        }
        check(cartridgeCrc("genesis", smd) == cartridgeCrc("genesis", md) &&
                  cartridgeCrc("genesis", md) == static_cast<uint32_t>(::crc32(0L, md.data(), 32768)),
              "a Genesis ROM in the interleaved .smd layout is put back in order");
        check(cartridgeCrc("nes", {}) == 0, "no ROM, no CRC");
    }

    // ---- Discs on the disk: a sheet, its tracks, a list of discs
    {
        char tmpl[] = "/tmp/cabinetos-gungames-XXXXXX";
        const char* made = ::mkdtemp(tmpl);
        check(made != nullptr, "a scratch folder");
        if (made) {
            const std::string root = made;
            std::vector<uint8_t> track1(4 * kRawFrame);
            for (size_t i = 0; i < track1.size(); ++i) track1[i] = static_cast<uint8_t>(i % 251);
            std::vector<uint8_t> track2(3 * kRawFrame, 0x5A);
            cab::writeBytes(root + "/g (Track 1).bin", track1);
            cab::writeBytes(root + "/g (Track 2).bin", track2);
            cab::writeBytes(root + "/one.bin", joined({&track1, &track2}));
            const std::string split =
                "FILE \"g (Track 1).bin\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n"
                "FILE \"g (Track 2).bin\" BINARY\n  TRACK 02 AUDIO\n    INDEX 00 00:00:00\n    INDEX 01 00:00:02\n";
            const std::string single =
                "FILE \"one.bin\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n"
                "  TRACK 02 AUDIO\n    INDEX 00 00:00:04\n    INDEX 01 00:00:06\n";
            cab::writeBytes(root + "/g.cue", std::vector<uint8_t>(split.begin(), split.end()));
            cab::writeBytes(root + "/one.cue", std::vector<uint8_t>(single.begin(), single.end()));
            const std::string m3u = "g.cue\n";
            cab::writeBytes(root + "/g.m3u", std::vector<uint8_t>(m3u.begin(), m3u.end()));
            const uint32_t want = static_cast<uint32_t>(::crc32(0L, track1.data(), static_cast<uInt>(track1.size())));
            const std::string key = "track:" + std::to_string(track1.size()) + ":" + hex8(want);
            const std::set<int64_t> listed = {static_cast<int64_t>(track1.size())};
            check(trackKey(root + "/g.cue", 0, listed) == key,
                  "a sheet's first track, in a file of its own, is known by its length and CRC");
            check(trackKey(root + "/one.cue", 0, listed) == key,
                  "and in one file with the next track, cut at that track's first index");
            check(trackKey(root + "/g (Track 1).bin", 0, listed) == key, "and an image of one track");
            check(trackKey(firstDisc(root + "/g.m3u"), 0, listed) == key, "a list of discs is known by its first");
            check(trackKey(root + "/g.cue", 0, {123}).empty(),
                  "a track no gun game's length is not read");
            check(trackKey(root + "/missing.cue", 0, listed).empty(), "and a sheet that is not there gives nothing");
            check(cartridge(root + "/missing.nes").empty(), "a cartridge that is not there gives nothing");
            for (const char* f : {"/g (Track 1).bin", "/g (Track 2).bin", "/one.bin", "/g.cue", "/one.cue", "/g.m3u"})
                ::unlink((root + f).c_str());
            ::rmdir(root.c_str());
        }
    }

    // ---- THE SHIPPED LIST, where the test runs from frontend/ as CI runs it:
    // fingerprints read off MMagTech's own copies of these games
    // (2026-11-28), each its system's way.
    if (std::ifstream shipped("data/light-gun-games.txt"); shipped) {
        List real;
        parse(shipped, real);
        auto gun = [&](const char* slug, const std::string& key) {
            const auto it = real.games.find(std::string(slug) + " " + key);
            return it == real.games.end() ? std::string() : it->second.gun;
        };
        check(gun("nes", "crc:24598791") == "gun" && gun("nes", "crc:5112dc21") == "gun",
              "in the shipped list, Duck Hunt and Wild Gunman by their ROMs without their headers");
        check(gun("snes", "crc:b141ea99") == "gun" && gun("snes", "crc:5aff8cd5") == "justifier" &&
                  real.games.at("snes crc:3042b049").option("reversedbuttons=true"),
              "Super Scope 6, Lethal Enforcers with the Justifier, and Operation Thunderbolt the other way round");
        check(gun("genesis", "crc:3575a030") == "gun" && gun("sms", "crc:205caae8") == "gun",
              "Body Count, and the Master System's Operation Wolf");
        check(gun("sms", "crc:861b6e79") == "gun" && gun("sms", "crc:0bd8da96").empty(),
              "Assault City's Light Phaser version, and not its pad version");
        check(gun("psx", "serial:SLUS00164") == "justifier" && gun("psx", "serial:SLUS00405") == "gun" &&
                  gun("ps2", "serial:SLUS20219") == "gun" && gun("ps3", "serial:NPUB30760") == "gun",
              "Area 51, Time Crisis, Time Crisis II and The House of the Dead: Overkill by their discs' codes");
        check(gun("saturn", "serial:81802") == "gun" && gun("saturn", "serial:T15102H") == "gun" &&
                  gun("dc", "serial:51002") == "gun" && gun("dc", "serial:5116050") == "gun" &&
                  gun("segacd", "serial:T111055") == "gun" && gun("segacd", "serial:T95035") == "justifier",
              "and the Sega discs' codes: The House of the Dead, Chaos Control, Confidential Mission, "
              "Crime Patrol, Snatcher");
        check(gun("segacd", "track:242677008:662784f2") == "gun" && gun("segacd", "serial:T11105").empty() &&
                  gun("saturn", "track:63532224:8dc2d5dd") == "gun",
              "Mad Dog McCree by its data track, the code on its disc not being its box's");
        check(gun("psx", "serial:SCUS94900").empty() && gun("snes", "crc:b19ed489").empty(),
              "and no other game: Crash Bandicoot, Super Mario World");
    } else {
        std::printf("  --    the shipped list is not at data/light-gun-games.txt from here\n");
    }
    return failures;
}

}  // namespace lightgun
