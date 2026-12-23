// A question with a few answers, over any screen (choice.h): asked, and its
// answer handed to whoever asked, with the slots that must follow the ask
// (#398, restructure batch e).

#include "app.h"

#include <utility>

using namespace design;   // NOLINT: the design system's names (design.h, motion.h, card.h)

void App::askChoice(const std::string& title, const std::string& detail,
                    std::vector<std::string> options, int focus,
                    std::function<void(int)> then) {
    choiceThen = std::move(then);
    choiceStep = nullptr;
    choiceBack = nullptr;
    const MadeWay was = makeWayForChoice();
    choiceScreen.open(title, detail, std::move(options), focus);
    if (was.dim > 0.0f) choiceScreen.follow(was.dim, was.going);
}

// ONE BOX AFTER ANOTHER (an answer that asks again, a PIN and then a
// question): the first fades out, then the next fades in, and the dim behind
// them stays as it is. The first goes on fading as a copy of itself, so the
// next can have the box. Until #862 the first was gone in one frame and the
// screen behind flashed bright between the two.
//
// A PIN pad over a box that is still open leaves that box where it is.
App::MadeWay App::makeWayForChoice() {
    MadeWay was = makeWayFrom(choiceScreen, choiceGone);
    if (!pinScreen.isOpen()) was.add(makeWayFrom(pinScreen, pinGone));
    return was;
}

App::MadeWay App::makeWayForPin() {
    MadeWay was = makeWayFrom(pinScreen, pinGone);
    if (!choiceScreen.isOpen()) was.add(makeWayFrom(choiceScreen, choiceGone));
    return was;
}

void App::openPin(screens::PinScreen::Mode mode, const std::string& title,
                  const std::string& detail) {
    const MadeWay was = makeWayForPin();
    pinScreen.open(mode, title, detail);
    if (was.dim > 0.0f) pinScreen.follow(was.dim, was.going);
}

// What is still fading out, gone: it is in the picture a dissolve just took.
void App::forgetLeavingBoxes() {
    choiceGone.forget();
    pinGone.forget();
    if (choiceScreen.leaving()) choiceScreen.forget();
    if (pinScreen.leaving()) pinScreen.forget();
}

void App::choiceOutcome(screens::ChoiceScreen::Outcome o) {
    using O = screens::ChoiceScreen::Outcome;
    if (o == O::None) return;
    if (o == O::Stepped) {
        if (auto step = choiceStep) step(choiceScreen.stepped());
        return;
    }
    if (o == O::Cancelled && choiceBack) {
        auto back = std::move(choiceBack);
        choiceBack = nullptr;
        choiceThen = nullptr;
        choiceScreen.close();
        back();
        return;
    }
    if (o == O::Chosen && choiceScreen.staysOpen()) {
        // A copy: the answer may open another question over this one.
        if (auto then = choiceThen) then(choiceScreen.chosen());
        return;
    }
    choiceScreen.close();
    auto then = std::move(choiceThen);
    choiceThen = nullptr;
    if (o == O::Chosen && then) then(choiceScreen.chosen());
}
