// What a card on the NFC reader does (#892): on Home and every other screen, at
// Who's playing?, while somebody is switched to, while a game loads and over
// one that runs. The reader and the rules are nfc.h, asked here once a frame
// (followNfc, from the frame loop and from watchStandalone); the cover that
// drops is nfccover.h, held here until the game is on the screen. A card's game
// starts exactly as Home's Resume does (launchById, pendingResume), as whoever
// is signed in, and everything that stops a start stops this one.

#include "app.h"

#include <algorithm>
#include <cstdio>

#include "cache.h"
#include "catalog.h"
#include "overlaywin.h"
#include "players.h"
#include "prefs.h"
#include "storage.h"

using namespace design;   // NOLINT: the design system's names (design.h, motion.h, card.h)
namespace nfc = cab::nfc;

namespace {

constexpr const char* kNotFound = "Game not found";
constexpr const char* kOffline = "Not available offline";
// How long either stays over a game being played, where nobody may press.
constexpr float kOverGameSeconds = 4.0f;
constexpr float kCoverGone = 0.30f;
// A program's window has the screen this long before the cover goes: its first
// picture. With nothing to say so, this long after the program began.
constexpr float kAfterWindow = 0.5f, kNoWindowKnown = 3.0f, kWindowGiveUp = 60.0f;

std::string keptPath() { return storage::configDir() + "/" + nfc::kKeptFile; }

// A game on the drive here, by its own record (cache::rememberGame).
bool onDrive(int romId, romm::Game* out) {
    return cache::find(romId).present && romm::gameFromJson(cache::gameRecord(romId), out);
}

// How the reader's rule asks RomM, on a worker with a client of its own.
nfc::Ask askWith(romm::Client& client) {
    const auto answer = [](bool ok, bool notFound) {
        return ok ? nfc::Found::Yes : notFound ? nfc::Found::No : nfc::Found::Away;
    };
    nfc::Ask ask;
    ask.byNumber = [&client, answer](int number, romm::Game* out) {
        std::string err;
        bool gone = false;
        const bool ok = client.fetchGame(number, out, &err, &gone);
        return answer(ok, gone);
    };
    ask.byHash = [&client, answer](const std::string& md5, romm::Game* out) {
        std::string err;
        bool gone = false;
        const bool ok = client.fetchGameByHash(md5, out, &err, &gone);
        return answer(ok, gone);
    };
    ask.ofSystem = [&client](const std::string& system, std::vector<romm::Game>* out) {
        std::string err;
        std::vector<romm::Platform> all;
        if (!client.fetchPlatforms(&all, &err)) return nfc::Found::Away;
        for (const romm::Platform& p : all)
            if (p.fsSlug == system)
                return client.fetchGames(p.id, out, &err) ? nfc::Found::Yes : nfc::Found::Away;
        return nfc::Found::No;
    };
    return ask;
}

}  // namespace

void App::startNfc() {
    const std::string boot = update::bootId(), last = prefs::get("nfc_boot", "");
    nfcFlow.turnedOn = nfc::turnedOn(last, boot);
    if (nfcFlow.turnedOn) prefs::set("nfc_boot", boot);
    nfc::start();
}

void App::followNfc(float dt) {
    if (nfcFlow.step == NfcFlow::Step::Finding) {
        NfcAnswer a;
        if (nfcFindJob.take(&a, nullptr, nullptr)) nfcFound(std::move(a));
    }
    takeNfcCard();
    nfcStep();
    followNfcGame(dt);
    // HELD DOWN while the cover is there, whatever lifts it on the way: a game
    // that was left, somebody switched to. Home never shows in between. Not over
    // a program running or coming up, where nothing draws the curtain: it would
    // come down later, over the pause menu.
    if (nfcCover.covers() && !(standaloneRun.active() && !standalonePaused))
        curtain.retarget(1.0f, kCurtainDown);
}

// ---- A card put on ---------------------------------------------------------

void App::takeNfcCard() {
    const nfc::Card c = nfc::now();
    if (c.visit == nfcFlow.seen) return;
    // A DEVICE IS STREAMING: the console is its, as with every controller in
    // the room (players.h). Before the wake below, so a card neither lights the
    // device's dimmed picture nor keeps its stream from ending by itself.
    if (players::streaming()) {
        nfcFlow.seen = c.visit;
        std::fprintf(stderr, "[nfc] a device is streaming: a card does nothing\n");
        return;
    }
    // THERE BEFORE THE READER WAS: only a console just turned on starts it, not
    // one back from Sleep or Steam or started again, nor a reader plugged in
    // with a card on it.
    if (c.wasThere && !(c.visit == 1 && nfcFlow.turnedOn && c.on)) {
        nfcFlow.seen = c.visit;
        std::fprintf(stderr, "[nfc] that card starts nothing until it is put on again\n");
        return;
    }
    // THE START-UP SCREEN lifts onto Who's playing? first.
    if (arriving && whoScreen.isOpen()) return;
    // IT WAKES THE SCREEN, as a press does, and is taken on the frame after,
    // when Who's playing? has been asked if it is to be (idleFrame).
    if (idleShown != idle::Level::Awake) {
        idleWatch.input(clockSeconds());
        return;
    }
    nfcFlow.seen = c.visit;
    idleWatch.input(clockSeconds());
    // A pill waiting for a press goes: the last card's answer is not this one's.
    menuNotice.pressed();
    nfcCard(c.game);
}

nfc::Where App::nfcWhere(int number, int romId) {
    using Step = NfcFlow::Step;
    nfc::Where w;
    // A STREAM, LINKUP FROM THE INVITE TO THE END, the console at work on
    // itself, and the light gun's calibration screen. Afterwards the card is
    // put on again.
    w.closed = players::streaming() || linkupSessionOpen() || linkUp.picking || linkupNextOpen ||
               !linkupAnswering.empty() || poweringDown || leaving != Leave::None ||
               upd.state == update::State::Installing || drives::formatting() || steamInstall ||
               gunCal.open();
    const bool leavingGame = exitPending || standaloneRun.stopping() || relaunchRomId != 0 ||
                             nfcFlow.step == Step::Dropping || nfcFlow.step == Step::Leaving;
    w.loading = leavingGame || nfcFlow.step == Step::Launching ||
                (launchJob.playWhenReady && (launchJob.busy() || launchJob.waiting()));
    w.gameUp = !w.loading && (playing || standaloneRun.active());
    if (w.gameUp)
        w.ownCard = (number > 0 && number == nfcFlow.runningNumber) ||
                    (romId > 0 && romId == session.romId);
    else if (nfcFlow.step != Step::None)
        w.ownCard = number > 0 && number == nfcFlow.number;
    else
        w.ownCard = romId > 0 && romId == launchJob.romId;
    w.who = whoScreen.isOpen();
    // From the list: their PIN being typed, or a guest asked about the last one.
    const bool asking = (pinScreen.isOpen() && pinPicked) ||
                        (choiceScreen.isOpen() && choiceScreen.title() == kKeepGuestTitle);
    w.switching = switchPendingId != 0 || (asking && !w.who);
    return w;
}

void App::nfcCard(int number) {
    const nfc::Where w = nfcWhere(number, 0);
    const nfc::Does does = nfc::whatItDoes(w);
    if (does == nfc::Does::Nothing) {
        if (!w.closed) nfcFlow.next.reset();   // the game on its way, put on again
        std::fprintf(stderr, "[nfc] nothing for a card to do here\n");
        return;
    }
    if (does == nfc::Does::PutBack) {
        nfcFlow.next.reset();
        nfcPutBack();
        return;
    }
    // THE LAST CARD PUT ON IS THE ONE THAT COUNTS, once the one before it has
    // been looked up or its game is up.
    if (nfcFlow.step == NfcFlow::Step::Finding) { nfcFlow.next = number; return; }
    if (does == nfc::Does::AfterLoad) {
        if (nfcWaitsForDownload())
            menuNotice.say(launchJob.title + " is still downloading", Tone::Info);
        else
            nfcFlow.next = number;
        return;
    }
    if (number <= 0) { nfcCannot(kNotFound); return; }
    nfcFind(number);
}

// ---- Which game it is ------------------------------------------------------

void App::nfcFind(int number) {
    nfcFlow.step = NfcFlow::Step::Finding;
    nfcFlow.number = number;
    nfcFlow.romId = 0;
    NfcAnswer here;
    if (const auto it = lib.byRomId.find(number);
        it != lib.byRomId.end() && cache::find(number).present) {
        here.found = nfc::Found::Yes;
        here.game = games[static_cast<size_t>(it->second)];
        nfcFound(std::move(here));
        return;
    }
    if (!rommAddress || romm::serverAway()) {
        if (onDrive(number, &here.game)) here.found = nfc::Found::Yes;
        nfcFound(std::move(here));
        return;
    }
    auto client = std::make_shared<romm::Client>();
    client->copySignIn(liveClient);
    nfcFindJob.start([client, number, path = keptPath()](NfcAnswer& a, std::string&) {
        nfc::Kept was;
        const bool knew = nfc::kept(path, number, &was);
        a.found = nfc::find(askWith(*client), number, knew ? &was : nullptr, &a.game);
        // It went away as it was asked: what is on the drive still plays.
        if (a.found == nfc::Found::Away && onDrive(number, &a.game)) a.found = nfc::Found::Yes;
        return true;
    });
}

void App::nfcFound(NfcAnswer a) {
    nfcFlow.step = NfcFlow::Step::None;
    const int number = nfcFlow.number;
    if (a.found != nfc::Found::Yes) {
        std::fprintf(stderr, "[nfc] game %d: %s\n", number,
                     a.found == nfc::Found::No ? "RomM has none" : "RomM is away");
        nfcCannot(a.found == nfc::Found::No ? kNotFound : kOffline);
        return;
    }
    const int romId = a.game.id;
    if (!lib.byRomId.count(romId)) appendGame(lib, a.game);
    std::fprintf(stderr, "[nfc] game %d is %s (%s)%s\n", number, a.game.name.c_str(),
                 a.game.platformName.c_str(), romId == number ? "" : ", under a new number");

    // ASKED AGAIN: the screen may have moved on while RomM answered.
    const nfc::Where w = nfcWhere(number, romId);
    switch (nfc::whatItDoes(w)) {
        case nfc::Does::Nothing: nfcStop(true); return;
        case nfc::Does::PutBack: nfcPutBack(); return;
        case nfc::Does::AfterLoad: nfcFlow.next = number; return;
        case nfc::Does::AskSwitch:
            if (!nfcRefused(a.game)) nfcAskSwitch(number, romId);
            return;
        case nfc::Does::AfterSwitch:
            nfcFlow.romId = romId;
            nfcFlow.step = NfcFlow::Step::AfterSwitch;
            return;
        case nfc::Does::DropAtWho:
            nfcFlow.romId = romId;
            nfcFlow.step = NfcFlow::Step::AtWho;
            // One that cannot be played drops none: its page says why, once
            // somebody is in.
            if (catalog::playable(a.game))
                nfcDrop(whoScreen.besidePad() ? NfcCover::Place::Beside : NfcCover::Place::Who);
            else
                nfcCover.release(kCoverGone);
            return;
        case nfc::Does::Start: break;
    }
    if (nfcRefused(a.game)) { nfcStop(true); return; }
    nfcFlow.romId = romId;
    closeWhatIsOpen("a card's game starts");
    nfcFlow.step = NfcFlow::Step::Dropping;
    nfcDrop(NfcCover::Place::Middle);
}

// "Game not found" and "Not available offline": on whatever is up, which stays
// as it is, until a press; over a game being played, for four seconds.
void App::nfcCannot(const char* why) {
    const bool inPlay = (playing || standaloneRun.active()) && !overlayOpen;
    nfcStop(true);
    menuNotice.say(why, Tone::Problem);
    menuNotice.overAll = true;
    if (inPlay) menuNotice.life = kOverGameSeconds;
    else menuNotice.holdUntilPress = true;
}

// WHAT STOPS ANY START STOPS THIS ONE, in the same words, before a cover drops:
// another game downloading, no controller that plays it, a game this console
// cannot play. True when it was stopped, and said.
bool App::nfcRefused(const romm::Game& g) {
    if (launchJob.busy() && launchJob.romId != g.id) {
        menuNotice.say(launchJob.title + " is still downloading", Tone::Info);
        return true;
    }
    if (!catalog::playable(g)) {
        const catalog::Coverage cov = catalog::coverageFor(g);
        std::fprintf(stderr, "[nfc] %s cannot be played here: %s\n", g.name.c_str(),
                     cov.reason ? cov.reason : "no reason given");
        if (playing || standaloneRun.active()) {
            menuNotice.say(cov.reason ? cov.reason : "Can't be played here", Tone::Problem);
        } else {
            closeWhatIsOpen("a card's game cannot be played");
            showWhyUnplayable(g.id);
        }
        return true;
    }
    const screens::ControllersOn on = controllersOn();
    return refuseStartWithoutController(g.id, on.remote && !on.other);
}

// ---- On its way ------------------------------------------------------------

void App::nfcDrop(NfcCover::Place at) {
    const auto it = lib.byRomId.find(nfcFlow.romId);
    if (it == lib.byRomId.end()) return;
    // An earlier card's answer goes as this one's cover comes.
    if (menuNotice.overAll) {
        menuNotice.holdUntilPress = false;
        menuNotice.life = std::min(menuNotice.life, 0.3f);
    }
    nfcCover.drop(cards[static_cast<size_t>(it->second)], at);
    if (at == NfcCover::Place::Middle) curtain.retarget(1.0f, kCurtainDown);
    else whoScreen.setRoom(true);
}

// Nothing on its way any more: the cover goes, and the curtain it held.
void App::nfcStop(bool curtainUp) {
    const bool held = nfcCover.covers() || nfcFlow.heldCurtain;
    if (nfcCover.covers() && whoScreen.isOpen()) whoScreen.close();
    nfcCover.release(kCoverGone);
    whoScreen.setRoom(false);
    nfcFlow.step = NfcFlow::Step::None;
    nfcFlow.number = nfcFlow.romId = 0;
    nfcFlow.heldCurtain = false;
    if (curtainUp && held) curtain.retarget(0.0f, kCurtainUp);
}

// SOMEBODY IS IN: chosen at Who's playing? as who the console already was, or
// just switched to. True when a card was waiting for them, and has the screen.
bool App::nfcPersonIsIn(bool switched) {
    using Step = NfcFlow::Step;
    const bool waits = nfcFlow.step == Step::AtWho || nfcFlow.step == Step::AfterSwitch;
    if (!waits) {
        // Still being looked up, with the last card's cover over the names.
        if (nfcFlow.step != Step::Finding || !nfcCover.holding()) return false;
        nfcCover.to(NfcCover::Place::Middle);
        return true;
    }
    if (switched) {
        // THEIR LIBRARY IS NOT THE LAST PERSON'S: the game is looked up again as
        // theirs, with the screen held as it is.
        nfcFlow.heldCurtain = true;
        nfcFind(nfcFlow.number);
        return true;
    }
    // One with no cover starts from Home (nfcStep), where it is refused.
    if (!nfcCover.holding()) return false;
    nfcCover.to(NfcCover::Place::Middle);
    nfcFlow.step = Step::Dropping;
    return true;
}

void App::nfcStep() {
    using Step = NfcFlow::Step;
    if ((poweringDown || leaving != Leave::None) && nfcFlow.step != Step::None &&
        nfcFlow.step != Step::Finding) {
        nfcFlow.next.reset();
        nfcStop(false);
    }
    // A STREAM BEGAN while a card waited for somebody to be chosen: whoever
    // streams chooses a person, not that card's game.
    if (players::streaming() && !switchPendingId &&
        (nfcFlow.step == Step::AtWho || nfcFlow.step == Step::AfterSwitch))
        nfcStop(false);
    const bool gameUp = playing || standaloneRun.active();
    switch (nfcFlow.step) {
        case Step::None:
        case Step::Finding: break;
        case Step::AtWho:
            // One that was downloading to be played took the screen (pumpWho).
            if (gameUp) { nfcStop(false); break; }
            if (switchPendingId) break;
            if (!whoScreen.isOpen()) {
                const int number = nfcFlow.number;
                nfcStop(false);
                nfcCard(number);
                break;
            }
            if (nfcCover.holding()) {
                nfcCover.to(whoScreen.besidePad() ? NfcCover::Place::Beside
                                                  : NfcCover::Place::Who);
                whoScreen.setRoom(true);
            }
            break;
        case Step::AfterSwitch:
            // Backed out of, or refused: nothing starts.
            if (!nfcWhere(nfcFlow.number, 0).switching) nfcStop(false);
            break;
        case Step::Dropping:
            // THE DROP ENDS BEFORE ANYTHING STOPS THE DRAWING: leaving a game
            // and loading one both do.
            if (curtain.value() < 0.995f || !nfcCover.still()) break;
            whoScreen.close();
            if (!gameUp) { nfcLaunch(); break; }
            // The normal way out, as Exit to Home, with its save.
            nfcFlow.step = Step::Leaving;
            if (standaloneRun.active()) {
                overlayOpen = false;
                overlayFade.retarget(0.0f, overlayFadeSeconds);
                stopStandaloneGame();
            } else {
                exitToHome();
            }
            break;
        case Step::Leaving:
            if (!gameUp && !exitPending && !launchJob.busy() && !launchJob.waiting()) nfcLaunch();
            break;
        case Step::Launching:
            if (gameUp) {
                nfcGameIsUp();
                nfcCover.noBar();
                // A program comes up under the cover (followNfcCoverOverProgram).
                if (playing || standalonePaused) nfcCover.release(kCurtainUp);
                if (nfcCover.holding()) break;
                nfcFlow.step = Step::None;
                nfcFlow.holding.began();
            } else if (!launchJob.busy() && !launchJob.waiting()) {
                // Refused, failed or stopped, and said where every start says
                // so: back to the screen that was there.
                nfcStop(true);
            } else if (nfcWaitsForDownload()) {
                const int64_t total = launchJob.total.load();
                using Stage = LaunchJob::Stage;
                const Stage st = launchJob.stage.load();
                const bool known = total > 0 && (st == Stage::Downloading || st == Stage::Firmware);
                nfcCover.setBar(known ? static_cast<float>(launchJob.got.load()) /
                                            static_cast<float>(total)
                                      : -1.0f);
            }
            break;
    }
    // A CARD PUT ON WHILE A GAME WAS LOADING, now that it is up, or is not coming.
    if (nfcFlow.next && (nfcFlow.step == Step::None || nfcFlow.step == Step::AtWho) &&
        !nfcWhere(*nfcFlow.next, 0).loading) {
        const int number = *nfcFlow.next;
        nfcFlow.next.reset();
        nfcCard(number);
    }
}

// HOME'S RESUME, to the letter (activateHome): the newest state, held on
// "Press (A) to continue", or the beginning. Nobody's controller leads it.
void App::nfcLaunch() {
    nfcFlow.notOnDrive = !cache::find(nfcFlow.romId).present;
    if (!launchById(nfcFlow.romId)) { nfcStop(true); return; }
    forgetLaunchAsks();
    pendingResume = true;
    launchJob.startedByPad = 0;
    launchJob.startedByGun = false;
    nfcFlow.step = NfcFlow::Step::Launching;
}

// THE GAME HAS TO COME FIRST: the bar, and B. All of the way to the game, its
// BIOS and RomM's first byte too. One on the drive already shows none, unless
// it has to be unpacked or set up first.
bool App::nfcWaitsForDownload() {
    if (!launchJob.busy() || launchJob.busyFor < kProgressDelay) return false;
    if (nfcFlow.notOnDrive && launchJob.romId == nfcFlow.romId) return true;
    // Bytes coming, whatever it is called: a BIOS and its game are one stage.
    if (launchJob.total.load() > 0) return true;
    switch (launchJob.stage.load()) {
        case LaunchJob::Stage::Converting:
        case LaunchJob::Stage::Unpacking:
        case LaunchJob::Stage::Installing:
        case LaunchJob::Stage::SettingUpWindows: return true;
        default: return false;
    }
}

// Every press while the cover has the screen. True when it was the cover's: B
// asks to stop a download, and the rest do nothing.
bool App::nfcTakes(const SDL_Event& e) {
    if (!nfcCover.covers()) return false;
    // The Power menu over it is its own.
    if (overlayOpen && !playing && !standalonePaused) return false;
    using screens::Nav;
    Nav n = Nav::Down;
    bool nav = true;
    if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        switch (e.gbutton.button) {
            case SDL_GAMEPAD_BUTTON_DPAD_UP: n = Nav::Up; break;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN: n = Nav::Down; break;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: n = Nav::Left; break;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: n = Nav::Right; break;
            case SDL_GAMEPAD_BUTTON_SOUTH: n = Nav::Activate; break;
            case SDL_GAMEPAD_BUTTON_EAST: n = Nav::Back; break;
            default: nav = false;
        }
    } else if (e.type == SDL_EVENT_KEY_DOWN) {
        if (e.key.repeat) return true;
        switch (e.key.key) {
            case SDLK_UP: n = Nav::Up; break;
            case SDLK_DOWN: n = Nav::Down; break;
            case SDLK_LEFT: n = Nav::Left; break;
            case SDLK_RIGHT: n = Nav::Right; break;
            case SDLK_RETURN:
            case SDLK_SPACE: n = Nav::Activate; break;
            case SDLK_ESCAPE:
            case SDLK_BACKSPACE: n = Nav::Back; break;
            default: nav = false;
        }
    } else {
        // A stick moves the question as it moves any other; with none there is
        // nothing for it to move.
        return e.type == SDL_EVENT_TEXT_INPUT ||
               (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && !choiceScreen.isOpen());
    }
    if (!nav) return true;
    if (choiceScreen.isOpen()) {
        navigate(n);
    } else if (n == Nav::Back && nfcFlow.step == NfcFlow::Step::Launching &&
               nfcWaitsForDownload()) {
        screens::Result res;
        res.value = launchJob.romId;
        pressStopDownload(res);
    }
    return true;
}

// ---- Over a game -----------------------------------------------------------

// A card's game has the screen.
void App::nfcGameIsUp() {
    if (nfcFlow.runningRom == nfcFlow.romId) return;
    nfcFlow.runningRom = nfcFlow.romId;
    nfcFlow.runningNumber = nfcFlow.number;
    nfcFlow.there = false;
    nfcFlow.programUp = -1.0f;
    nfcFlow.programFor = 0.0f;
    // HOW TO FIND IT AGAIN, should RomM give it another number.
    if (const auto it = lib.byRomId.find(nfcFlow.romId); it != lib.byRomId.end())
        nfc::keep(keptPath(), games[static_cast<size_t>(it->second)], nfcFlow.number);
    // HOME IS WHAT IT LEAVES TO, whatever screen the card found.
    goToDestination(BarHome);
    homeFromTheStart();
}

// THE CARD IN THE SLOT (nfc::Holding): lifted, the pause menu.
void App::followNfcGame(float dt) {
    if (!playing && !standaloneRun.active()) {
        nfcFlow.runningRom = nfcFlow.runningNumber = 0;
        nfcFlow.holding.ended();
        return;
    }
    const nfc::Card c = nfc::now();
    // A READER PULLED OUT PAUSES NOTHING, and says nothing about the card.
    if (!nfcFlow.runningRom || !c.reader) return;
    const bool there = c.on && c.game == nfcFlow.runningNumber;
    nfcFlow.holding.tick(dt, there);
    const bool lifted = nfcFlow.there && !there;
    nfcFlow.there = there;
    if (!lifted || !nfcFlow.holding.holds() || overlayOpen ||
        nfcFlow.step != NfcFlow::Step::None)
        return;
    const nfc::Where w = nfcWhere(0, 0);
    if (w.closed || !w.gameUp) return;
    std::fprintf(stderr, "[nfc] lifted: pausing\n");
    if (standaloneRun.active()) openStandaloneMenu();
    else toggleOverlay();
}

// Its own card again: the menu goes, a question over it too, and the game goes
// on. Not for a tap's game, which a card never paused.
void App::nfcPutBack() {
    if (!nfcFlow.holding.holds() || !overlayOpen) return;
    std::fprintf(stderr, "[nfc] put back: going on\n");
    closeOverlay(/*cue=*/false);
}

void App::nfcAskSwitch(int number, int romId) {
    if (standaloneRun.active() && !standalonePaused) openStandaloneMenu();
    else if (playing && !overlayOpen) toggleOverlay();
    if (!overlayOpen) return;   // it is closing by itself
    askChoice("Switch games?", "", {"Yes", "No"}, 0, [this, number, romId](int i) {
        if (i != 0) { closeOverlay(); return; }
        nfcFlow.number = number;
        nfcFlow.romId = romId;
        nfcFlow.step = NfcFlow::Step::Dropping;
        nfcDrop(NfcCover::Place::Middle);
    });
    choiceBack = [this]() { closeOverlay(); };
}

// ---- Drawing ---------------------------------------------------------------

// Over the names it is part of that screen (drawWho); anywhere else it is over
// the curtain, with what can be asked over it.
void App::drawNfcCover(float sc) {
    screens::Ctx ctx{renderer, text, images, sc, &cards};
    nfcCover.draw(ctx);
    if (!nfcCover.covers() || playing || standaloneRun.active()) return;
    if (overlayFade.value() > 0.001f) {
        drawPauseScrim();
        drawPauseMenu(sc);
    }
    if (choiceScreen.visible()) {
        choiceScreen.draw(ctx);
        renderer.setContentAlpha(1.0f);
    }
}

// A PROGRAM COMING UP (standalone_play.cpp): the cover stays on this window,
// over it, until its own window has the screen.
void App::followNfcCoverOverProgram(float dt) {
    if (nfcCover.holding()) {
        using Up = cab::overlaywin::Under;
        nfcFlow.programFor += dt;
        const Up up = cab::overlaywin::under(window);
        if (up == Up::Program && nfcFlow.programUp < 0.0f) {
            nfcFlow.programUp = 0.0f;
            std::fprintf(stderr, "[nfc] its window is up after %.1f s\n", nfcFlow.programFor);
        }
        if (nfcFlow.programUp >= 0.0f) nfcFlow.programUp += dt;
        if (nfcFlow.programUp >= kAfterWindow || nfcFlow.programFor >= kWindowGiveUp ||
            (up == Up::Unknown && nfcFlow.programFor >= kNoWindowKnown))
            nfcCover.release(kCurtainUp);
    }
    nfcCover.tick(dt, images);
    drawOverGame();
    if (!nfcCover.visible()) standaloneClearFrames = 30;
}
