// The NFC reader and the rules of a card (nfc.h).

#include "nfc.h"

#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <sstream>
#include <string_view>
#include <thread>

#include "fileio.h"

namespace cab::nfc {
namespace {

// THE USB SERIAL CHIPS A READER IS LOOKED FOR BEHIND, vendor and product. One
// so far, the only one tried: the CH340. Another PN532 with another chip is a
// line here and one in 72-cabinetos-nfc-reader.rules, once a real one has been
// tried.
struct Chip { const char* vendor; const char* product; };
constexpr Chip kChips[] = {{"1a86", "7523"}};

constexpr auto kLookEvery = std::chrono::milliseconds(200);
constexpr auto kFindEvery = std::chrono::seconds(2);
constexpr int kMisses = 3;
// A card that is there but will not be read is asked this often before it
// counts as one with no game on it: it may still be on its way down.
constexpr int kReadTries = 4;
// The most of a card that is read: an NTAG216, the largest, has 888 bytes.
constexpr size_t kMostMemory = 888;

int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

std::string firstLine(const std::string& path) {
    const std::vector<uint8_t> b = cab::readToEnd(path);
    const std::string s(b.begin(), b.end());
    return s.substr(0, s.find('\n'));
}

// A PHONE MAKES UP A NEW NUMBER FOR ITSELF AT EVERY LOOK, and by the standard
// it starts with 08: all of them are one card, or a phone left on the reader
// would be a new card five times a second.
std::string settled(const std::string& uid) {
    return uid.size() == 8 && uid.rfind("08", 0) == 0 ? "a phone" : uid;
}

}  // namespace

// --- What is written on a card ----------------------------------------------------

bool textOn(const std::vector<uint8_t>& m, std::string* text, bool* more) {
    text->clear();
    *more = false;
    const auto need = [&] { *more = true; return false; };
    size_t i = 0;
    for (;;) {
        if (i >= m.size()) return need();
        const uint8_t kind = m[i];
        if (kind == 0x00) { ++i; continue; }
        if (kind == 0xFE) return false;
        if (i + 1 >= m.size()) return need();
        size_t size = m[i + 1];
        i += 2;
        if (size == 0xFF) {
            if (i + 2 > m.size()) return need();
            size = static_cast<size_t>(m[i]) << 8 | m[i + 1];
            i += 2;
        }
        if (kind != 0x03) { i += size; if (i > kMostMemory) return false; continue; }
        if (size < 3 || size > kMostMemory) return false;
        if (i + size > m.size()) return need();

        // The first record of the message: a link, or plain text.
        const uint8_t* r = m.data() + i;
        const uint8_t head = r[0];
        const size_t typeLen = r[1];
        size_t at = 2, len = 0;
        if (head & 0x10) {
            len = r[at++];
        } else {
            if (size < 6) return false;
            for (int k = 0; k < 4; ++k) len = len << 8 | r[at++];
        }
        size_t idLen = 0;
        if (head & 0x08) {
            if (at >= size) return false;
            idLen = r[at++];
        }
        if (len == 0 || len > size || typeLen > size || at + typeLen + idLen + len > size)
            return false;
        const std::string type(reinterpret_cast<const char*>(r + at), typeLen);
        at += typeLen + idLen;
        const std::string body(reinterpret_cast<const char*>(r + at), len);
        if (type == "U") {
            static const char* const kStarts[] = {"", "http://www.", "https://www.", "http://",
                                                  "https://"};
            const uint8_t start = static_cast<uint8_t>(body[0]);
            *text = (start < 5 ? kStarts[start] : "") + body.substr(1);
        } else if (type == "T") {
            const size_t lang = 1 + (static_cast<uint8_t>(body[0]) & 0x3F);
            if (lang < body.size()) *text = body.substr(lang);
        }
        return !text->empty();
    }
}

int gameNumber(const std::string& link) {
    static constexpr std::string_view kMark = "/rom/";
    for (size_t at = link.find(kMark); at != std::string::npos; at = link.find(kMark, at + 1)) {
        size_t i = at + kMark.size();
        int64_t n = 0;
        const size_t from = i;
        while (i < link.size() && link[i] >= '0' && link[i] <= '9' && n <= INT32_MAX)
            n = n * 10 + (link[i++] - '0');
        const bool ends = i >= link.size() ||
                          !(std::isalnum(static_cast<unsigned char>(link[i])) || link[i] == '_');
        if (i > from && ends && n > 0 && n <= INT32_MAX) return static_cast<int>(n);
    }
    return 0;
}

// --- A card put on and taken off --------------------------------------------------

Watch::Said Watch::look(const std::string& seen) {
    const std::string uid = settled(seen);
    if (uid.empty()) {
        if (uid_.empty() || ++misses_ < kMisses) return Said::Nothing;
        reset();
        return Said::Off;
    }
    misses_ = 0;
    if (uid == uid_) return Said::Nothing;
    const bool had = !uid_.empty();
    uid_ = uid;
    return had ? Said::Swapped : Said::On;
}

// --- The rules --------------------------------------------------------------------

bool turnedOn(const std::string& lastBoot, const std::string& boot) {
    return !boot.empty() && boot != lastBoot;
}

Does whatItDoes(const Where& w) {
    if (w.closed) return Does::Nothing;
    if (w.gameUp) return w.ownCard ? Does::PutBack : Does::AskSwitch;
    if (w.loading) return w.ownCard ? Does::Nothing : Does::AfterLoad;
    if (w.switching) return Does::AfterSwitch;
    if (w.who) return Does::DropAtWho;
    return Does::Start;
}

void Holding::tick(float dt, bool cardOn) {
    if (asked_ || (wait_ -= dt) > 0.0f) return;
    asked_ = true;
    holds_ = cardOn;
}

// --- A game that got a new number -------------------------------------------------

namespace {

std::vector<Kept> readKept(const std::string& path) {
    std::vector<Kept> out;
    const std::vector<uint8_t> b = cab::readBytes(path);
    std::istringstream in(std::string(b.begin(), b.end()));
    for (std::string line; std::getline(in, line);) {
        std::istringstream l(line);
        std::string number;
        Kept k;
        // The file's name last: it is the one part that may hold anything.
        if (!std::getline(l, number, '\t') || !std::getline(l, k.md5, '\t') ||
            !std::getline(l, k.system, '\t') || !std::getline(l, k.file))
            continue;
        k.number = std::atoi(number.c_str());
        if (k.number > 0) out.push_back(std::move(k));
    }
    return out;
}

}  // namespace

bool kept(const std::string& path, int number, Kept* out) {
    for (const Kept& k : readKept(path))
        if (k.number == number) { *out = k; return true; }
    return false;
}

bool keep(const std::string& path, const romm::Game& g, int number) {
    if (number <= 0 || g.fsName.empty() || g.platformFsSlug.empty() ||
        (g.fsName + g.platformFsSlug + g.md5).find_first_of("\t\n") != std::string::npos)
        return false;
    std::vector<Kept> all = readKept(path);
    const Kept mine{number, g.md5, g.platformFsSlug, g.fsName};
    const auto it = std::find_if(all.begin(), all.end(),
                                 [&](const Kept& k) { return k.number == number; });
    if (it != all.end()) {
        if (it->md5 == mine.md5 && it->system == mine.system && it->file == mine.file) return true;
        *it = mine;
    } else {
        all.push_back(mine);
    }
    std::string text;
    for (const Kept& k : all)
        text += std::to_string(k.number) + '\t' + k.md5 + '\t' + k.system + '\t' + k.file + '\n';
    return cab::writeBytes(path, text);
}

const romm::Game* sameGame(const std::vector<romm::Game>& games, const Kept& was) {
    const romm::Game* one = nullptr;
    for (const romm::Game& g : games) {
        if (g.platformFsSlug != was.system) continue;
        if (was.md5.empty() ? g.fsName != was.file : g.md5 != was.md5) continue;
        if (one) return nullptr;   // two of them: which is a guess
        one = &g;
    }
    return one;
}

Found find(const Ask& ask, int number, const Kept* was, romm::Game* out) {
    if (number <= 0) return Found::No;
    const Found asked = ask.byNumber(number, out);
    if (asked != Found::No || !was) return asked;
    if (!was->md5.empty()) {
        // RomM answers with the first file of that hash, on any system: a
        // copy in another folder is not this game, which may be beside it.
        romm::Game g;
        const Found f = ask.byHash(was->md5, &g);
        if (f != Found::Yes) return f;
        if (g.platformFsSlug == was->system && g.md5 == was->md5) {
            *out = std::move(g);
            return Found::Yes;
        }
    }
    std::vector<romm::Game> games;
    const Found f = ask.ofSystem(was->system, &games);
    if (f != Found::Yes) return f;
    const romm::Game* one = sameGame(games, *was);
    if (!one) return Found::No;
    *out = *one;
    return Found::Yes;
}

// --- The reader -------------------------------------------------------------------

std::vector<Port> portsIn(const std::string& devices) {
    std::vector<Port> out;
    const std::vector<std::string> names = cab::listNames(devices);
    for (const std::string& name : names) {
        if (name.find(':') != std::string::npos) continue;
        const std::string at = devices + "/" + name;
        const std::string vendor = firstLine(at + "/idVendor"), product = firstLine(at + "/idProduct");
        const bool ours = std::any_of(std::begin(kChips), std::end(kChips), [&](const Chip& c) {
            return vendor == c.vendor && product == c.product;
        });
        if (!ours) continue;
        // Its interfaces are listed beside it, `3-2` and `3-2:1.0`, and a
        // serial port is a folder in one.
        for (const std::string& face : names) {
            if (face.rfind(name + ":", 0) != 0) continue;
            for (const std::string& tty : cab::listNames(devices + "/" + face))
                if (tty.rfind("ttyUSB", 0) == 0)
                    out.push_back({"/dev/" + tty, name + " " + firstLine(at + "/devnum")});
        }
    }
    return out;
}

void Reader::close() {
    if (fd_ >= 0) ::close(fd_);
    fd_ = -1;
    uid_.clear();
    buf_.clear();
}

Reader::Opened Reader::open(const std::string& port) {
    close();
    lost_ = false;
    fd_ = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) return Opened::NotYet;
    // Nobody else may open it while it is the reader's: a loader of arcade
    // games, or the light guns' software, looks through the serial ports too.
    ::ioctl(fd_, TIOCEXCL);
    termios t{};
    if (::tcgetattr(fd_, &t) != 0) { close(); return Opened::NotAReader; }
    ::cfmakeraw(&t);
    t.c_cflag |= CLOCAL | CREAD;
    ::cfsetispeed(&t, B115200);
    ::cfsetospeed(&t, B115200);
    if (::tcsetattr(fd_, TCSANOW, &t) != 0) { close(); return Opened::NotAReader; }

    // ASKED ONCE: woken, told to work as a reader, and asked what it is. The
    // first words after a wake can go unheard, so that much is said again.
    std::vector<uint8_t> a;
    std::vector<uint8_t> wake(16, 0x00);
    wake[0] = wake[1] = 0x55;
    bool awake = false;
    for (int i = 0; i < 3 && !awake && !lost_; ++i) {
        if (::write(fd_, wake.data(), wake.size()) < 0 && errno != EAGAIN) break;
        awake = ask({0x14, 0x01, 0x14, 0x01}, &a);
    }
    if (!awake || !ask({0x02}, &a) || a.size() < 4 || a[0] != 0x32) {
        close();
        return Opened::NotAReader;
    }
    std::fprintf(stderr, "[nfc] a PN532 on %s, firmware %d.%d\n", port.c_str(), a[1], a[2]);
    // Answer soon when there is no card, rather than wait for one.
    ask({0x32, 0x05, 0xFF, 0x01, 0x02}, &a);
    return Opened::Yes;
}

bool Reader::take(size_t n, int64_t until, uint8_t* out) {
    while (buf_.size() < n) {
        const int64_t left = until - nowMs();
        if (left <= 0) return false;
        pollfd p{fd_, POLLIN, 0};
        const int r = ::poll(&p, 1, static_cast<int>(left));
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return false;
        uint8_t got[256];
        const ssize_t k = ::read(fd_, got, sizeof got);
        if (k < 0 && (errno == EAGAIN || errno == EINTR) && !(p.revents & (POLLHUP | POLLERR)))
            continue;
        if (k <= 0) { lost_ = true; return false; }   // unplugged
        buf_.insert(buf_.end(), got, got + k);
    }
    std::copy_n(buf_.begin(), n, out);
    buf_.erase(buf_.begin(), buf_.begin() + static_cast<long>(n));
    return true;
}

// One command and its answer, in the PN532's own frames (its user manual,
// 6.2.1): 00 00 FF, the length and its complement, D4 and the command, the
// sum's complement, 00. It acknowledges first, then answers D5.
bool Reader::ask(const std::vector<uint8_t>& cmd, std::vector<uint8_t>* answer, int waitMs) {
    answer->clear();
    if (fd_ < 0) return false;
    buf_.clear();
    ::tcflush(fd_, TCIFLUSH);
    const uint8_t len = static_cast<uint8_t>(cmd.size() + 1);
    std::vector<uint8_t> f = {0x00, 0x00, 0xFF, len, static_cast<uint8_t>(-len), 0xD4};
    uint8_t sum = 0xD4;
    for (const uint8_t b : cmd) { f.push_back(b); sum = static_cast<uint8_t>(sum + b); }
    f.push_back(static_cast<uint8_t>(-sum));
    f.push_back(0x00);
    if (::write(fd_, f.data(), f.size()) != static_cast<ssize_t>(f.size())) {
        if (errno != EAGAIN) lost_ = true;
        return false;
    }
    const int64_t until = nowMs() + waitMs;
    for (;;) {
        uint8_t was = 0xFF, b = 0xFF;
        while (!(was == 0x00 && b == 0xFF)) {
            was = b;
            if (!take(1, until, &b)) return false;
        }
        uint8_t head[2];
        if (!take(2, until, head)) return false;
        if (head[0] == 0x00 && head[1] == 0xFF) continue;   // the acknowledgement
        if (static_cast<uint8_t>(head[0] + head[1]) != 0) return false;
        std::vector<uint8_t> body(head[0] + 1u);
        if (!take(body.size(), until, body.data())) return false;
        uint8_t all = 0;
        for (const uint8_t x : body) all = static_cast<uint8_t>(all + x);
        if (all != 0) return false;
        body.pop_back();
        if (body.size() == 1 && body[0] == 0x7F) return false;   // refused
        if (body.size() < 2 || body[0] != 0xD5 || body[1] != static_cast<uint8_t>(cmd[0] + 1))
            continue;
        answer->assign(body.begin() + 2, body.end());
        return true;
    }
}

bool Reader::page(int first, std::vector<uint8_t>* sixteen) {
    std::vector<uint8_t> a;
    if (!ask({0x40, 0x01, 0x30, static_cast<uint8_t>(first)}, &a) || a.size() < 17 ||
        (a[0] & 0x3F) != 0)
        return false;
    sixteen->assign(a.begin() + 1, a.begin() + 17);
    return true;
}

bool Reader::look(std::string* uid) {
    uid->clear();
    std::vector<uint8_t> a;
    // The same card still there answers a read at once.
    if (!uid_.empty() && page(0, &a)) { *uid = uid_; return true; }
    uid_.clear();
    if (lost_) return false;
    // One answer lost on the wire is not a reader gone.
    bool answered = false;
    for (int i = 0; i < 3 && !answered && !lost_; ++i) answered = ask({0x4A, 0x01, 0x00}, &a);
    if (!answered) return false;
    if (a.empty() || a[0] == 0) return true;
    if (a.size() < 6 || a.size() < 6u + a[5]) return true;
    char hex[3];
    for (int i = 0; i < a[5]; ++i) {
        std::snprintf(hex, sizeof hex, "%02x", a[6u + static_cast<size_t>(i)]);
        uid_ += hex;
    }
    *uid = uid_;
    return true;
}

bool Reader::read(int* game) {
    *game = 0;
    for (int tries = 0; tries < kReadTries; ++tries) {
        std::vector<uint8_t> memory, four;
        for (int p = 4;; p += 4) {
            // THE CARD REFUSED: past its own end, or one this cannot read.
            if (!page(p, &four)) break;
            memory.insert(memory.end(), four.begin(), four.end());
            std::string text;
            bool more = false;
            if (textOn(memory, &text, &more)) { *game = gameNumber(text); return true; }
            if (!more || memory.size() >= kMostMemory) return true;
        }
        if (lost_) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(80));
        std::string uid;
        if (!look(&uid) || (uid.empty() && tries == kReadTries - 1)) return false;
    }
    return true;   // there, and nothing on it this can read
}

// --- The thread -------------------------------------------------------------------

namespace {

// Never destroyed: the thread uses it until the process has gone.
std::mutex& cardLock() {
    static std::mutex* m = new std::mutex;
    return *m;
}
Card gCard;

template <class F>
void change(F f) {
    std::lock_guard<std::mutex> lk(cardLock());
    f(gCard);
}

// CABINETOS_NFC NAMES A SERIAL PORT TO USE IN PLACE OF A REAL READER'S: a
// pretend one's (tools/nfc-pretend-reader.py), or a name with nothing behind
// it, which keeps a test run off a real reader (CONTRIBUTING.md, "Running and
// testing").
std::vector<Port> ports() {
    if (const char* env = std::getenv("CABINETOS_NFC"); env && *env) {
        std::vector<Port> one;
        if (::access(env, F_OK) == 0) one.push_back({env, "CABINETOS_NFC"});
        return one;
    }
    return portsIn("/sys/bus/usb/devices");
}

void watchCards(Reader& reader) {
    Watch watch;
    // SEEN IN THE FIRST LOOKS, IT WAS THERE BEFORE THE READER: more than one,
    // since a look can miss a card that is there. Still so while a card first
    // seen then has not been read yet.
    bool unread = false;
    // SAID TO BE THERE ONLY ONCE THE CARD HAS BEEN LOOKED FOR: a reader back for
    // a moment with nothing seen on it yet would read as a card lifted.
    int looks = 0;
    for (std::string uid; reader.look(&uid); std::this_thread::sleep_for(kLookEvery)) {
        if (looks++ == 1) change([](Card& c) { c.reader = true; });
        const Watch::Said said = watch.look(uid);
        const bool wasThere = looks <= kMisses || unread;
        unread = false;
        if (said == Watch::Said::Off) {
            change([](Card& c) { c.on = false; });
            std::fprintf(stderr, "[nfc] the card is off\n");
        }
        if (said != Watch::Said::On && said != Watch::Said::Swapped) continue;
        int game = 0;
        if (!reader.read(&game)) {
            // Gone before it was read: a card waved past is nothing, and one
            // on its way down is seen again at the next look.
            if (said == Watch::Said::Swapped) change([](Card& c) { c.on = false; });
            watch.reset();
            unread = wasThere;
            continue;
        }
        if (game) std::fprintf(stderr, "[nfc] a card%s: game %d\n", wasThere ? " was there" : "", game);
        else std::fprintf(stderr, "[nfc] a card%s with no game on it\n", wasThere ? " was there" : "");
        change([&](Card& c) {
            ++c.visit;
            c.game = game;
            c.on = c.reader = true;
            c.wasThere = wasThere;
        });
    }
}

void run() {
    std::set<std::string> leftAlone;   // asked, and not a PN532: by plugging in
    std::string couldNot;
    for (;; std::this_thread::sleep_for(kFindEvery)) {
        const std::vector<Port> all = ports();
        // One pulled out is forgotten, so put back it is asked again.
        std::erase_if(leftAlone, [&](const std::string& was) {
            return std::none_of(all.begin(), all.end(),
                                [&](const Port& p) { return p.path + " " + p.plugged == was; });
        });
        for (const Port& p : all) {
            const std::string name = p.path + " " + p.plugged;
            if (leftAlone.count(name)) continue;
            Reader reader;
            const Reader::Opened o = reader.open(p.path);
            if (o == Reader::Opened::NotYet) {
                // The user's only once udev has said so: asked again.
                if (couldNot != name)
                    std::fprintf(stderr, "[nfc] %s would not open: %s\n", p.path.c_str(),
                                 std::strerror(errno));
                couldNot = name;
                continue;
            }
            if (o == Reader::Opened::NotAReader) {
                std::fprintf(stderr, "[nfc] %s is not a PN532, and is left alone\n", p.path.c_str());
                leftAlone.insert(name);
                continue;
            }
            watchCards(reader);
            change([](Card& c) { c.reader = c.on = false; });
            std::fprintf(stderr, "[nfc] the reader stopped answering\n");
            break;
        }
    }
}

}  // namespace

void start() {
    static std::once_flag once;
    std::call_once(once, [] { std::thread(run).detach(); });
}

Card now() {
    std::lock_guard<std::mutex> lk(cardLock());
    return gCard;
}

}  // namespace cab::nfc
