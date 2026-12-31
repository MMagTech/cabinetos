// `--nfc-test` (#892, nfc.h): the reader against a pretend PN532 on a pretend
// serial port, what is written on a card, a card that flickers, what a card
// does everywhere, and a game that got a new number. No reader is needed or
// touched, and no server is asked.

#include "nfc.h"

#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

#include "fileio.h"

namespace cab::nfc {
namespace {

// A card's memory from page 4 on, with this link on it as a phone writes one.
std::vector<uint8_t> memoryWith(const std::string& link, size_t bytes = 504, bool lockFirst = false) {
    std::string body = link;
    uint8_t start = 0;
    if (link.rfind("https://", 0) == 0) { start = 4; body = link.substr(8); }
    else if (link.rfind("http://", 0) == 0) { start = 3; body = link.substr(7); }
    std::vector<uint8_t> rec;
    const size_t len = body.size() + 1;
    if (len < 256) rec = {0xD1, 0x01, static_cast<uint8_t>(len), 'U', start};
    else rec = {0xC1, 0x01, 0, 0, static_cast<uint8_t>(len >> 8), static_cast<uint8_t>(len), 'U', start};
    rec.insert(rec.end(), body.begin(), body.end());
    std::vector<uint8_t> m;
    if (lockFirst) m = {0x01, 0x03, 0xA0, 0x0C, 0x34};
    m.push_back(0x03);
    if (rec.size() < 255) {
        m.push_back(static_cast<uint8_t>(rec.size()));
    } else {
        m.push_back(0xFF);
        m.push_back(static_cast<uint8_t>(rec.size() >> 8));
        m.push_back(static_cast<uint8_t>(rec.size()));
    }
    m.insert(m.end(), rec.begin(), rec.end());
    m.push_back(0xFE);
    m.resize(bytes, 0);
    return m;
}

// What sits on the other end of the serial port.
class Pretend {
public:
    enum class Kind { Pn532, OtherChip, Silent };
    explicit Pretend(Kind kind) : kind_(kind) {
        fd_ = ::posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd_ < 0 || ::grantpt(fd_) != 0 || ::unlockpt(fd_) != 0) return;
        if (const char* n = ::ptsname(fd_)) name = n;
        termios t{};
        ::tcgetattr(fd_, &t);
        ::cfmakeraw(&t);
        ::tcsetattr(fd_, TCSANOW, &t);
        port_ = ::open(name.c_str(), O_RDWR | O_NOCTTY | O_CLOEXEC);
        th_ = std::thread([this] { run(); });
    }
    ~Pretend() { pullOut(); }
    void pullOut() {
        stop_ = true;
        if (th_.joinable()) th_.join();
        if (port_ >= 0) ::close(port_);
        if (fd_ >= 0) ::close(fd_);
        port_ = fd_ = -1;
    }
    void put(std::vector<uint8_t> uid, std::vector<uint8_t> memory, bool readable = true) {
        std::lock_guard<std::mutex> lk(m_);
        uid_ = std::move(uid);
        memory_ = std::move(memory);
        readable_ = readable;
        found_ = false;
    }
    void lift() { put({}, {}); }
    int written() const { return written_; }
    int commands() const { return commands_; }

    std::string name;

private:
    void run() {
        std::vector<uint8_t> in;
        while (!stop_) {
            pollfd p{fd_, POLLIN, 0};
            if (::poll(&p, 1, 10) <= 0 || !(p.revents & POLLIN)) {
                // Nobody has it open: a hang-up, answered at once every time.
                if (p.revents & POLLHUP) std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }
            uint8_t b[256];
            const ssize_t n = ::read(fd_, b, sizeof b);
            if (n <= 0) continue;
            written_ += static_cast<int>(n);
            // A real port's lock goes as whoever took it closes it. This one is
            // held open here, and still locked it could not be asked twice.
            ::ioctl(port_, TIOCNXCL);
            in.insert(in.end(), b, b + n);
            answerAll(in);
        }
    }
    void answerAll(std::vector<uint8_t>& in) {
        for (size_t i = 0; i + 6 < in.size(); ++i) {
            if (in[i] != 0 || in[i + 1] != 0 || in[i + 2] != 0xFF) continue;
            const size_t len = in[i + 3];
            if (static_cast<uint8_t>(len + in[i + 4]) != 0 || in[i + 5] != 0xD4) continue;
            if (in.size() < i + 7 + len) return;   // the rest is coming
            const std::vector<uint8_t> cmd(in.begin() + static_cast<long>(i) + 6,
                                           in.begin() + static_cast<long>(i + 5 + len));
            in.erase(in.begin(), in.begin() + static_cast<long>(i + 7 + len));
            ++commands_;
            if (kind_ != Kind::Silent) answer(cmd);
            i = static_cast<size_t>(-1);
        }
    }
    void send(const std::vector<uint8_t>& f) {
        if (::write(fd_, f.data(), f.size()) < 0) stop_ = true;
    }
    void reply(uint8_t cmd, const std::vector<uint8_t>& body) {
        const uint8_t len = static_cast<uint8_t>(body.size() + 2);
        std::vector<uint8_t> f = {0, 0, 0xFF, len, static_cast<uint8_t>(-len), 0xD5,
                                  static_cast<uint8_t>(cmd + 1)};
        uint8_t sum = static_cast<uint8_t>(0xD5 + cmd + 1);
        for (const uint8_t b : body) { f.push_back(b); sum = static_cast<uint8_t>(sum + b); }
        f.push_back(static_cast<uint8_t>(-sum));
        f.push_back(0);
        send(f);
    }
    void answer(const std::vector<uint8_t>& cmd) {
        send({0, 0, 0xFF, 0, 0xFF, 0});
        std::lock_guard<std::mutex> lk(m_);
        switch (cmd[0]) {
            case 0x02:
                reply(0x02, {static_cast<uint8_t>(kind_ == Kind::Pn532 ? 0x32 : 0x07), 1, 6, 7});
                break;
            case 0x4A: {
                if (uid_.empty()) { reply(0x4A, {0}); break; }
                std::vector<uint8_t> b = {1, 1, 0, 0x44, 0, static_cast<uint8_t>(uid_.size())};
                b.insert(b.end(), uid_.begin(), uid_.end());
                found_ = true;
                reply(0x4A, b);
                break;
            }
            case 0x40: {
                const size_t page = cmd.size() > 3 ? cmd[3] : 0;
                const size_t at = page < 4 ? 0 : (page - 4) * 4;
                if (uid_.empty() || !found_ || (page >= 4 && (!readable_ || at >= memory_.size()))) {
                    reply(0x40, {0x01});
                    break;
                }
                std::vector<uint8_t> b(17, 0);
                for (size_t k = 0; page >= 4 && k < 16 && at + k < memory_.size(); ++k)
                    b[k + 1] = memory_[at + k];
                reply(0x40, b);
                break;
            }
            default: reply(cmd[0], {}); break;
        }
    }

    Kind kind_;
    int fd_ = -1, port_ = -1;   // this end, and the reader's
    std::thread th_;
    std::atomic<bool> stop_{false};
    std::atomic<int> written_{0}, commands_{0};
    std::mutex m_;
    std::vector<uint8_t> uid_, memory_;
    bool readable_ = true;
    bool found_ = false;   // a card answers no read until it has been looked for
};

romm::Game game(int id, const char* system, const char* file, const char* md5) {
    romm::Game g;
    g.id = id;
    g.name = file;
    g.platformFsSlug = system;
    g.fsName = file;
    g.md5 = md5;
    return g;
}

template <class F>
bool within(int ms, F f) {
    for (int i = 0; i < ms / 20; ++i) {
        if (f()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return f();
}

}  // namespace

int test() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++failures;
    };
    const std::string link = "https://romm.example/rom/4321";
    const std::vector<uint8_t> uidA = {4, 1, 2, 3, 4, 5, 6}, uidB = {4, 9, 9, 9, 9, 9, 9};

    std::printf("What is on a card\n");
    check(gameNumber(link) == 4321, "the number in a RomM link");
    check(gameNumber("http://192.0.2.1:8080/rom/7/details?x=1") == 7, "with a port, a path and more after it");
    check(gameNumber("romm.example/rom/12") == 12, "with no http in front");
    check(gameNumber("https://romm.example/rom/12ab") == 0 && gameNumber("https://romm.example/rom/") == 0 &&
              gameNumber("https://romm.example/platform/12") == 0 && gameNumber("") == 0,
          "any other link is no game");
    check(gameNumber("https://romm.example/rom/99999999999999") == 0, "nor a number past any game's");
    {
        std::string text;
        bool more = false;
        check(textOn(memoryWith(link), &text, &more) && text == link, "a link as a phone writes it");
        check(textOn(memoryWith(link, 504, true), &text, &more) && text == link,
              "with a card's own lock bytes before it");
        const std::string longLink = "https://" + std::string(280, 'a') + ".example/rom/5";
        check(textOn(memoryWith(longLink), &text, &more) && text == longLink, "a very long one");
        std::vector<uint8_t> part = memoryWith(link);
        part.resize(16);
        check(!textOn(part, &text, &more) && more, "half of it asks for the rest");
        check(!textOn({0x03, 0x00, 0xFE, 0x00}, &text, &more) && !more, "a blank card has none");
        check(!textOn(std::vector<uint8_t>(64, 0xFF), &text, &more) && !more, "nor one full of nonsense");
        const std::vector<uint8_t> words = {0x03, 0x0A, 0xD1, 0x01, 0x06, 'T', 0x02, 'e', 'n', 'a', 'b', 'c', 0xFE};
        check(textOn(words, &text, &more) && text == "abc", "plain text is read too");
    }

    std::printf("The reader\n");
    {
        Pretend p(Pretend::Kind::Pn532);
        Reader r;
        std::string uid;
        int n = -1;
        check(r.open(p.name) == Reader::Opened::Yes, "a PN532 answers");
        check(r.look(&uid) && uid.empty(), "with no card on it there is none");
        p.put(uidA, memoryWith(link));
        check(r.look(&uid) && uid == "04010203040506" && r.read(&n) && n == 4321, "a card is read");
        check(r.look(&uid) && !uid.empty(), "and is still there at the next look");
        p.put(uidB, memoryWith("https://" + std::string(700, 'b') + "/rom/88", 888));
        check(r.look(&uid) && r.read(&n) && n == 88, "a link longer than a small card holds");
        p.put(uidA, {0x03, 0x00, 0xFE, 0x00});
        check(r.look(&uid) && r.read(&n) && n == 0, "a blank card has no game");
        p.put(uidB, {}, false);
        check(r.look(&uid) && r.read(&n) && n == 0, "one that will not be read has none either");
        p.lift();
        check(r.look(&uid) && uid.empty(), "a card taken off is gone");
        p.pullOut();
        check(!r.look(&uid), "a reader pulled out says so");
    }
    {
        Pretend p(Pretend::Kind::Silent);
        Reader r;
        check(r.open(p.name) == Reader::Opened::NotAReader && !r.isOpen(),
              "a serial device that says nothing is no reader, and is closed");
        Pretend other(Pretend::Kind::OtherChip);
        check(r.open(other.name) == Reader::Opened::NotAReader, "nor is one that says it is something else");
        check(r.open("/dev/no-such-port") == Reader::Opened::NotYet, "a port that will not open is tried again");
    }
    {
        // Serial devices as Linux lists them: a reader's chip, a Sinden gun, and
        // chips near enough to the reader's to be mistaken for it.
        char dir[] = "/tmp/nfc-test-XXXXXX";
        if (!::mkdtemp(dir)) { check(false, "a folder to work in"); return failures; }
        const std::string root = dir;
        auto device = [&](const std::string& name, const char* vendor, const char* product, const char* tty) {
            std::filesystem::create_directories(root + "/" + name);
            std::filesystem::create_directories(root + "/" + name + ":1.0/" + tty);
            std::ofstream(root + "/" + name + "/idVendor") << vendor << "\n";
            std::ofstream(root + "/" + name + "/idProduct") << product << "\n";
            std::ofstream(root + "/" + name + "/devnum") << "7\n";
        };
        device("3-1", "16c0", "0f38", "ttyACM0");
        device("3-2", "1a86", "7523", "ttyUSB0");
        device("3-3", "0403", "6001", "ttyUSB1");
        device("3-4", "16c0", "0f01", "ttyUSB2");
        device("3-5", "2341", "0043", "ttyUSB3");
        device("3-6", "1a86", "55d4", "ttyUSB4");
        device("3-7", "2341", "7523", "ttyUSB5");
        const std::vector<Port> ports = portsIn(root);
        check(ports.size() == 1 && ports[0].path == "/dev/ttyUSB0",
              "only the reader's own USB chip is looked behind");
        std::ofstream(root + "/3-2/devnum") << "8\n";
        const std::vector<Port> again = portsIn(root);
        check(again.size() == 1 && again[0].plugged != ports[0].plugged, "plugged in again is another plugging in");

        std::printf("The thread\n");
        const std::string port = root + "/port";
        ::setenv("CABINETOS_NFC", port.c_str(), 1);
        Pretend silent(Pretend::Kind::Silent);
        std::filesystem::create_symlink(silent.name, port);
        start();
        within(6000, [&] { return silent.commands() >= 3; });
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
        const int asked = silent.written();
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));
        check(asked > 0 && silent.written() == asked && !now().reader,
              "a device that is not a PN532 is asked once and never written to again");

        std::filesystem::remove(port);
        std::this_thread::sleep_for(std::chrono::milliseconds(2500));
        auto first = std::make_unique<Pretend>(Pretend::Kind::Pn532);
        first->put(uidA, memoryWith(link));
        std::filesystem::create_symlink(first->name, port);
        check(within(6000, [] { return now().visit == 1; }) && now().game == 4321 && now().on &&
                  now().wasThere,
              "a card already on a reader is said to have been there");
        first->lift();
        check(within(2000, [] { return !now().on; }) && now().reader, "lifted, it is off");
        first->put(uidA, memoryWith(link));
        check(within(2000, [] { return now().visit == 2; }) && !now().wasThere, "put back, it is a new visit");

        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        first->lift();
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        first->put(uidA, memoryWith(link));
        std::this_thread::sleep_for(std::chrono::milliseconds(1200));
        check(now().visit == 2 && now().on, "one that flickers for a moment never left");

        first->put(uidB, memoryWith("https://romm.example/rom/9"));
        check(within(2000, [] { return now().visit == 3 && now().game == 9; }), "swapped for another, that one is new");

        std::filesystem::remove(port);
        first.reset();
        check(within(3000, [] { return !now().reader && !now().on; }), "a reader pulled out is gone");
        Pretend second(Pretend::Kind::Pn532);
        second.put(uidB, memoryWith("https://romm.example/rom/9"));
        std::filesystem::create_symlink(second.name, port);
        check(within(6000, [] { return now().visit == 4 && now().reader; }) && now().wasThere,
              "put back with a card on it, that card was there");
        std::filesystem::remove(port);
        second.pullOut();
        within(3000, [] { return !now().reader; });
        ::unsetenv("CABINETOS_NFC");

        std::printf("A game that got a new number\n");
        const std::string file = root + "/nfc-cards.txt";
        const romm::Game kirby = game(10, "gba", "Kirby (USA).gba", "aa11");
        const romm::Game mario = game(20, "switch", "Mario.nsp", "");
        check(keep(file, kirby, 10) && keep(file, mario, 20), "a line is kept for each");
        Kept k;
        check(kept(file, 20, &k) && k.md5.empty() && k.system == "switch" && k.file == "Mario.nsp",
              "with no hash too");
        romm::Game moved = kirby;
        moved.fsName = "Kirby (Europe).gba";
        check(keep(file, moved, 10) && kept(file, 10, &k) && k.file == "Kirby (Europe).gba" && kept(file, 20, &k),
              "the newest for a number stands, and the others stay");
        check(!kept(file, 11, &k), "a number never started has none");

        // The server: what it has by number, by hash, and on each system.
        std::vector<romm::Game> has;
        bool away = false;
        int hashes = 0;
        Ask ask;
        ask.byNumber = [&](int n, romm::Game* out) {
            if (away) return Found::Away;
            for (const romm::Game& g : has) if (g.id == n) { *out = g; return Found::Yes; }
            return Found::No;
        };
        ask.byHash = [&](const std::string& md5, romm::Game* out) {
            ++hashes;
            if (away) return Found::Away;
            for (const romm::Game& g : has) if (g.md5 == md5) { *out = g; return Found::Yes; }
            return Found::No;
        };
        ask.ofSystem = [&](const std::string&, std::vector<romm::Game>* out) {
            if (away) return Found::Away;
            *out = has;
            return Found::Yes;
        };
        const Kept wasKirby{10, "aa11", "gba", "Kirby (USA).gba"};
        const Kept wasMario{20, "", "switch", "Mario.nsp"};
        romm::Game got;
        has = {kirby};
        check(find(ask, 10, &wasKirby, &got) == Found::Yes && got.id == 10 && hashes == 0,
              "a number RomM has is that game, and nothing more is asked");
        has = {game(55, "gba", "Kirby renamed.gba", "aa11")};
        check(find(ask, 10, &wasKirby, &got) == Found::Yes && got.id == 55, "a new number is found by its hash");
        check(find(ask, 10, nullptr, &got) == Found::No, "but not a card that never started one");
        has = {game(56, "gba", "Kirby (USA).gba", "bb22")};
        check(find(ask, 10, &wasKirby, &got) == Found::No, "the same name with another hash is another file");
        has = {game(57, "gb", "Kirby (USA).gba", "aa11"), game(58, "gba", "Kirby (USA).gba", "aa11")};
        check(find(ask, 10, &wasKirby, &got) == Found::Yes && got.id == 58, "the copy on its own system is the one");
        has = {game(60, "switch", "Mario.nsp", ""), game(61, "gba", "Mario.nsp", "")};
        check(find(ask, 20, &wasMario, &got) == Found::Yes && got.id == 60, "with no hash, the same name on the same system");
        has = {game(60, "switch", "Mario.nsp", ""), game(62, "switch", "Mario.nsp", "")};
        check(find(ask, 20, &wasMario, &got) == Found::No, "two of the same name are never a guess");
        away = true;
        hashes = 0;
        check(find(ask, 10, &wasKirby, &got) == Found::Away && hashes == 0, "a server away is not a game gone");
        check(find(ask, 0, nullptr, &got) == Found::No, "a card with no number is not found, away or not");
        std::filesystem::remove_all(root);
    }

    std::printf("A card put on and taken off\n");
    {
        Watch w;
        using S = Watch::Said;
        check(w.look("a") == S::On && w.look("a") == S::Nothing, "on once");
        check(w.look("") == S::Nothing && w.look("") == S::Nothing && w.look("a") == S::Nothing && w.on(),
              "missed twice and seen again is no visit");
        w.look(""); w.look("");
        check(w.look("") == S::Off && !w.on(), "missed three times it is off");
        check(w.look("a") == S::On && w.look("b") == S::Swapped, "another in its place");
        w.reset();
        check(w.look("08aaaaaa") == S::On && w.look("08bbbbbb") == S::Nothing,
              "a phone, which names itself anew each time, is one card");
    }

    std::printf("When a card starts, pauses, or does nothing\n");
    check(turnedOn("", "boot-1") && turnedOn("boot-1", "boot-2"), "turned on: the card on the reader starts");
    check(!turnedOn("boot-1", "boot-1"), "started again, or back from Steam: it does not");
    check(!turnedOn("boot-1", ""), "nor when nothing can say");
    {
        using D = Does;
        Where w;
        check(whatItDoes(w) == D::Start, "Home, a page or a list: it starts");
        w.who = true;
        check(whatItDoes(w) == D::DropAtWho, "Who's playing?: over the faces first");
        w = {}; w.switching = true;
        check(whatItDoes(w) == D::AfterSwitch, "somebody being switched to: once they are in");
        w = {}; w.loading = true;
        check(whatItDoes(w) == D::AfterLoad, "a game loading: once it is up");
        w.ownCard = true;
        check(whatItDoes(w) == D::Nothing, "the one that is loading: nothing more");
        w = {}; w.gameUp = true;
        check(whatItDoes(w) == D::AskSwitch, "another game running: Switch games?");
        w.ownCard = true;
        check(whatItDoes(w) == D::PutBack, "its own: put back");
        bool never = true;
        for (int i = 0; i < 32; ++i) {
            Where all{true, (i & 1) != 0, (i & 2) != 0, (i & 4) != 0, (i & 8) != 0, (i & 16) != 0};
            never = never && whatItDoes(all) == D::Nothing;
        }
        check(never, "a stream, LinkUp, an update, a format or a calibration: nothing, whatever else is up");
    }
    {
        Holding h;
        h.tick(5.0f, true);
        check(!h.holds(), "a game no card started holds none");
        h.began();
        h.tick(0.5f, true);
        check(!h.holds(), "not before the look");
        h.tick(0.6f, true);
        check(h.holds(), "still there once the game runs: lifting it pauses");
        h.tick(1.0f, false);
        check(h.holds(), "and goes on doing so");
        h.ended();
        h.tick(5.0f, true);
        check(!h.holds(), "until the game has ended");
        h.began();
        h.tick(1.1f, false);
        h.tick(5.0f, true);
        check(!h.holds(), "gone at the look, it was a tap, and nothing pauses it after");
    }

    std::printf(failures ? "nfc: %d FAILED\n" : "nfc: all passed\n", failures);
    return failures;
}

}  // namespace cab::nfc
