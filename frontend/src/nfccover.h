// The cover that drops as a card starts its game (#892): the screen fades to
// Home's own background for that game, its cover falls in from above and
// lands, and stays still until the game is on the screen. ONLY EVER A GAME ON
// ITS WAY: nothing else drops one, and Play keeps its black curtain.
//
// WHERE IT STANDS is one of three places, and it glides between them: the
// middle; small, over the faces at Who's playing?; and small, over the face
// beside its PIN pad there. At Who's playing? it has no background of its own.
//
// It draws over the curtain (App::drawCurtain), which comes down under it, so
// everything that waits for a full curtain before it stops the frame loop
// waits here too. `still` says the drop has ended: loading a game stops the
// drawing, and a cover caught half way would hang there (App::takeFinishedJob).
//
// Who drops it, and when it goes: nfcflow.cpp.

#pragma once

#include "card.h"
#include "motion.h"
#include "screens.h"

class NfcCover {
public:
    enum class Place { Middle, Who, Beside };

    void drop(const design::Card& card, Place at);
    // Over to another place, gliding.
    void to(Place at);
    // Fades away over whatever is under it.
    void release(float seconds);
    // The thin bar under it, the cover's width: how much of the download has
    // come, 0 to 1, or a piece moving along it where nothing can say (< 0).
    void setBar(float fraction);
    void noBar() { bar_.retarget(0.0f, 0.2f); }

    bool visible() const { return holding_ || out_.value() > 0.001f; }
    // Dropped, and not told to go.
    bool holding() const { return holding_; }
    // Holding the whole screen: the middle, or on its way there.
    bool covers() const { return holding_ && at_ == Place::Middle; }
    bool still() const;
    // Where it stands, or stood as it went, is Who's playing?.
    bool overNames() const { return at_ != Place::Middle; }
    // Its background is all there is to see.
    bool full() const { return covers() && ground_.value() > 0.999f; }

    void tick(float dt, ui::ImageCache& images);
    void draw(screens::Ctx& c);

private:
    void drawGround(screens::Ctx& c, float a);
    void drawBar(screens::Ctx& c, float x, float y, float w, float a);

    design::Card card_;
    Place at_ = Place::Middle;
    bool holding_ = false;
    float since_ = 0.0f;       // since the drop was asked for; waits for the art
    float waited_ = 0.0f;
    float slide_ = 0.0f;       // the moving piece's clock
    float shown_ = -1.0f;      // the bar's fraction, gliding to what was said
    float fraction_ = -1.0f;
    design::Animated out_;     // 1 while it is there, 0 gone
    design::Animated ground_;
    design::Animated bar_;
    // Its middle and its width, each on its way to where it stands.
    design::Animated x_, y_, w_;
};
