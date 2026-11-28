// The PS2 window (#226): PCSX2 drawing into a window of its own under
// gamescope, opened before the load and closed after the unload, and the
// frame over it, where this window draws only what is over the game
// (#398, restructure batch f); and a light gun's border and aim with it
// (#575).

#include "app.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "lightgun.h"
#include "overlaywin.h"
#include "ps2.h"

using namespace design;   // NOLINT: the design system's names (design.h, motion.h, card.h)

// --ps2-copy: PCSX2 without a window of its own, every frame copied back for
// this window to draw, as before #226. For measuring the two side by side.
bool gPs2Copy = false;

void App::openPs2Window() {
    if (gPs2Copy || !std::getenv("GAMESCOPE_WAYLAND_DISPLAY")) return;
    const char* driver = SDL_GetCurrentVideoDriver();
    if (!driver || SDL_strcmp(driver, "x11") != 0) return;
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    ps2Window = SDL_CreateWindow("PlayStation 2", w, h, SDL_WINDOW_FULLSCREEN);
    if (!ps2Window) {
        std::fprintf(stderr, "[ps2] no window of its own (%s); copying frames\n",
                     SDL_GetError());
        return;
    }
    const auto xid = static_cast<unsigned long>(SDL_GetNumberProperty(
        SDL_GetWindowProperties(ps2Window), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
    const char* display = std::getenv("DISPLAY");
    SDL_GetWindowSizeInPixels(ps2Window, &w, &h);
    if (!xid || !ps2::setWindow(display ? display : "", xid, static_cast<unsigned>(w),
                                static_cast<unsigned>(h))) {
        std::fprintf(stderr, "[ps2] this PS2 library cannot take a window; copying frames\n");
        SDL_DestroyWindow(ps2Window);
        ps2Window = nullptr;
        return;
    }
    // This window steps over it, as for an emulator of its own: hidden,
    // marked, shown, because gamescope classifies a window when it maps.
    SDL_HideWindow(window);
    cab::overlaywin::mark(window, /*takeInput=*/false);
    SDL_ShowWindow(window);
    ps2InputOurs = false;
    renderer.setTransparentBackground(true);
    ps2ClearFrames = 30;
    std::fprintf(stderr, "[ps2] its own window 0x%lx, %dx%d\n", xid, w, h);
}

// THE LIGHT GUN'S BORDER OVER PCSX2's OWN WINDOW (#575 rule 9), once it is
// up (followGunsInGame): the window is made the screen's width and the height
// the border leaves, which gamescope shows unscaled in the middle of the
// screen, and this window, over it, draws the border round the whole screen
// (frameOverPs2Window, drawGamePicture). PCSX2's picture is then inside the
// border at the top and bottom; at the sides it is narrower than the window
// by more than the border at any shape up to 16:9. PCSX2 follows the new size
// itself at its next picture, when it finds its swap chain out of date.
void App::fitPs2WindowInBorder() {
    if (!ps2Window) return;
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    const int edge = static_cast<int>(std::lround(gunBorderEdge(h) * h / ui::kCanvasHeight));
    if (w <= 0 || h <= 4 * edge) return;
    SDL_SetWindowFullscreen(ps2Window, false);
    SDL_SetWindowSize(ps2Window, w, h - 2 * edge);
    SDL_SetWindowPosition(ps2Window, 0, edge);
    ps2WindowArea[0] = 0.0f;
    ps2WindowArea[1] = static_cast<float>(edge) / static_cast<float>(h);
    ps2WindowArea[2] = 1.0f;
    ps2WindowArea[3] = static_cast<float>(h - 2 * edge) / static_cast<float>(h);
    ps2ClearFrames = 30;
    std::fprintf(stderr, "[ps2] its window inside the light gun's border: %dx%d, %d px from the top\n",
                 w, h - 2 * edge, edge);
}

// WHERE PCSX2's PICTURE IS ON THE SCREEN, for a light gun's aim (#575): PCSX2
// says where it drew it in its window (ps2::gunPicture), laid onto where its
// window is. Only with PCSX2 in its own window; otherwise this window draws
// the picture and knows (drawGamePicture). The last place stays while PCSX2
// has none to give.
void App::followPs2Picture() {
    if (!ps2Window || !session.gunDevice) return;
    float p[4];
    if (!ps2::gunPicture(p)) return;
    const float* a = ps2WindowArea;
    gunPicture[0] = a[0] + p[0] * a[2];
    gunPicture[1] = a[1] + p[1] * a[3];
    gunPicture[2] = p[2] * a[2];
    gunPicture[3] = p[3] * a[3];
}

// After the game has stopped, which is when PCSX2 has let go of it.
void App::closePs2Window() {
    if (!ps2Window) return;
    SDL_DestroyWindow(ps2Window);
    ps2Window = nullptr;
    SDL_HideWindow(window);
    cab::overlaywin::unmark(window);
    SDL_ShowWindow(window);
    renderer.setTransparentBackground(false);
    ps2InputOurs = false;
    ps2WindowArea[0] = ps2WindowArea[1] = 0.0f;
    ps2WindowArea[2] = ps2WindowArea[3] = 1.0f;
}

// OVER PCSX2'S OWN WINDOW (#226) this window draws only what is over
// the game: the pause menu, a notice, the curtain, the dim. With none
// of them showing it draws nothing at all, as over an emulator of its
// own, so gamescope shows PCSX2's picture straight and this loop does
// not render 4K for nobody; the game above (pads, sound) still runs
// every pass. The menu has the controllers while it is up, so a press
// meant for it never reaches the game. In a light-gun game whose border
// is up, the frames left clear keep the border (#575 rule 9), drawn as
// four white bands of whole pixels, and gamescope keeps showing it.
// True when this frame is done: the frame loop goes straight to the next.
bool App::frameOverPs2Window() {
    if (ps2Window && playing) {
        const bool over = overlayOpen || overlayFade.value() > 0.001f ||
                          curtain.value() > 0.001f || menuNotice.alpha() > 0.001f ||
                          raToast.alpha() > 0.001f || dimLayer.value() > 0.001f;
        if (overlayOpen != ps2InputOurs) {
            cab::overlaywin::mark(window, /*takeInput=*/overlayOpen);
            ps2InputOurs = overlayOpen;
        }
        if (over) {
            ps2ClearFrames = 30;
        } else {
            if (ps2ClearFrames > 0) {
                --ps2ClearFrames;
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glDisable(GL_SCISSOR_TEST);
                glClearColor(0, 0, 0, 0);
                glClear(GL_COLOR_BUFFER_BIT);
                if (session.gunDevice && session.gunBorder) {
                    int w = 0, h = 0;
                    SDL_GetWindowSizeInPixels(window, &w, &h);
                    const int e =
                        static_cast<int>(std::lround(gunBorderEdge(h) * h / ui::kCanvasHeight));
                    glEnable(GL_SCISSOR_TEST);
                    glClearColor(1, 1, 1, 1);
                    const int bands[4][4] = {{0, 0, w, e}, {0, h - e, w, e}, {0, 0, e, h},
                                             {w - e, 0, e, h}};
                    for (const auto& b : bands) {
                        glScissor(b[0], b[1], b[2], b[3]);
                        glClear(GL_COLOR_BUFFER_BIT);
                    }
                    glDisable(GL_SCISSOR_TEST);
                }
                SDL_GL_SwapWindow(window);
            } else {
                // Until the next press or 4 ms: the pads are read again
                // that often, which is sooner than PCSX2 asks for them.
                SDL_WaitEventTimeout(nullptr, 4);
            }
            return true;
        }
    }
    return false;
}
