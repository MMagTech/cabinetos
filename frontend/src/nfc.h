// The NFC reader (#892): a card put on it starts its game. This file is the
// reader and the rules of a card, with nothing of the App in it; what a card
// does on each screen is nfcflow.cpp, and the cover that drops is
// nfccover.cpp. "Card" already means a game's tile in this code (card.h), so
// everything here says `nfc`.
//
// ONE KIND OF READER: a PN532 on a USB serial chip. The chip is in many other
// gadgets, so the console asks once whether a PN532 is behind it. No right
// answer, and it is closed and left alone until it is plugged in again. NEVER
// ANOTHER SERIAL DEVICE: a Sinden light gun is one, and only the chips in
// kChips (nfc.cpp) are ever opened. With no reader there is no setting, no row
// and nothing on the screen.
//
// WHAT IS ON A CARD is the game's RomM link, `<address>/rom/<number>`, written
// by a phone. Only the number is used and the address is never opened. A blank
// card, or one that cannot be read, has the number 0, which is no game.

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "romm_types.h"

namespace cab::nfc {

// --- The card on the reader ---------------------------------------------------

struct Card {
    bool reader = false;     // a PN532 is plugged in and answering
    uint32_t visit = 0;      // counts every card put on, from 1
    int game = 0;            // that card's number; 0 is no game
    bool on = false;         // that card is still there
    bool wasThere = false;   // it was there when the reader was found
};

// Starts the reader's thread, once for this process. It looks for a reader
// every two seconds and, with one, at the card five times a second.
void start();
// The last card, as the thread sees it now. Any thread.
Card now();

// --- What is written on a card --------------------------------------------------

// The link or text in a card's memory from page 4 on. False when more of the
// memory is needed (`*more`), or there is nothing there to read.
bool textOn(const std::vector<uint8_t>& memory, std::string* text, bool* more);
// The game's number in a link, or 0.
int gameNumber(const std::string& link);

// --- A card put on and taken off --------------------------------------------------

// ONE CARD LEFT THERE IS ONE VISIT, however the reader's sight of it flickers:
// it has gone once three looks in a row missed it, about half a second.
class Watch {
public:
    enum class Said { Nothing, On, Off, Swapped };
    // One look: the card's own number in hex, empty for none.
    Said look(const std::string& uid);
    bool on() const { return !uid_.empty(); }
    void reset() { uid_.clear(); misses_ = 0; }

private:
    std::string uid_;
    int misses_ = 0;
};

// --- The rules (nfcflow.cpp asks them) ----------------------------------------------

// Whether a card is started that was already there as the reader was found: the
// console was turned on with it. `lastBoot` is the boot the console wrote down
// last time it started, `boot` this one's. Back from Sleep, back from Steam and
// started again after a crash are all the same boot, so a game that brings the
// console down never starts itself in a loop.
bool turnedOn(const std::string& lastBoot, const std::string& boot);

// What the console is doing as a card is put on.
struct Where {
    bool closed = false;      // a stream, LinkUp, an update, a format, a calibration
    bool gameUp = false;      // a game is running, paused or not
    bool ownCard = false;     // and this is its card
    bool loading = false;     // a game is on its way onto the screen
    bool who = false;         // Who's playing? is asking
    bool switching = false;   // somebody is being switched to, or typing their PIN
};
enum class Does {
    Nothing,
    PutBack,      // the running game's own card (Holding says the rest)
    Start,
    DropAtWho,    // the cover above the faces, until somebody is chosen
    AfterSwitch,  // once they are in
    AfterLoad,    // once that game is up: AskSwitch
    AskSwitch,    // "Switch games?"
};
Does whatItDoes(const Where& w);

// THE CARD IN THE SLOT. Asked once, a moment after a card's game is running:
// gone by then, it was a tap, and nothing ever pauses that game. Still there,
// lifting it opens the pause menu and putting it back closes it.
class Holding {
public:
    // A game started by a card is running; the look comes kLookAfter later.
    void began() { wait_ = kLookAfter; asked_ = false; holds_ = false; }
    void ended() { asked_ = true; holds_ = false; }
    void tick(float dt, bool cardOn);
    bool holds() const { return holds_; }
    // Longer than the reader takes to notice a card has gone, so a tap that
    // ended as the game came up is a tap.
    static constexpr float kLookAfter = 1.0f;

private:
    float wait_ = 0.0f;
    bool asked_ = true, holds_ = false;
};

// --- A game that got a new number ------------------------------------------------------

// What is kept for a card's number once it has started a game: RomM's own hash
// of the file, the system, and the file's name.
struct Kept {
    int number = 0;
    std::string md5;
    std::string system;   // RomM's folder for it (fs_slug)
    std::string file;
};
// The file, in the console's config folder: that server's, gone at a sign out.
inline constexpr const char* kKeptFile = "nfc-cards.txt";
// One line each in `path`, the newest for a number standing.
bool keep(const std::string& path, const romm::Game& g, int number);
bool kept(const std::string& path, int number, Kept* out);

enum class Found { Yes, No, Away };
// How RomM is asked, so the test can stand in for it. Each answers Yes with
// the game, No when RomM says there is none, Away when it did not answer.
struct Ask {
    std::function<Found(int number, romm::Game* out)> byNumber;
    std::function<Found(const std::string& md5, romm::Game* out)> byHash;
    std::function<Found(const std::string& system, std::vector<romm::Game>* out)> ofSystem;
};
// THE GAME A CARD NAMES. By its number; and where RomM has none with it, by
// what was kept: its hash, or with no hash the one game of the same file name
// on the same system. One exact match or none, never a guess.
Found find(const Ask& ask, int number, const Kept* was, romm::Game* out);
// The one game among `games` that is what was kept, or nullptr.
const romm::Game* sameGame(const std::vector<romm::Game>& games, const Kept& was);

// `--nfc-test` (nfc_test.cpp), with a pretend PN532 on a pretend serial port.
// 0 when all pass.
int test();

// --- For the test -------------------------------------------------------------------------

// The serial ports of the readers' USB chips under `devices`
// (/sys/bus/usb/devices), each with the plugging-in it is from.
struct Port {
    std::string path;      // "/dev/ttyUSB0"
    std::string plugged;   // changes each time it is plugged in
};
std::vector<Port> portsIn(const std::string& devices);

// One PN532, asked over an open serial port. Every call blocks for at most a
// second.
class Reader {
public:
    ~Reader() { close(); }
    enum class Opened { Yes, NotAReader, NotYet };
    // NotYet when the port would not open: it may be ours in a moment.
    Opened open(const std::string& port);
    void close();
    bool isOpen() const { return fd_ >= 0; }
    // The card there now by its own number, empty for none. False when the
    // reader has stopped answering or been unplugged.
    bool look(std::string* uid);
    // The game on it, 0 for none; false when the card left before it was read.
    bool read(int* game);

private:
    bool ask(const std::vector<uint8_t>& cmd, std::vector<uint8_t>* answer, int waitMs = 1000);
    bool take(size_t n, int64_t until, uint8_t* out);
    bool page(int first, std::vector<uint8_t>* sixteen);
    int fd_ = -1;
    bool lost_ = false;
    std::string uid_;
    std::vector<uint8_t> buf_;
};

}  // namespace cab::nfc
