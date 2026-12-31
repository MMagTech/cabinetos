#include "overlaywin.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <dlfcn.h>
#include <initializer_list>

namespace cab::overlaywin {
namespace {

// libX11 IS OPENED AT RUNTIME, NOT LINKED, which is the same choice gpu.cpp
// makes for the Vulkan loader and for the same two reasons: this binary must
// still start on a machine without it, and adding a build dependency for an
// instrument is a poor trade. Xwayland is always present under gamescope, so
// in practice it is always there — but "in practice" is not a reason to fail
// to load.
//
// The three calls are declared by hand rather than included, because X11's
// headers typedef `Screen`, `Window` and `Font`, and this codebase has an
// `enum class Screen`. The types below are X11's own: XID and Atom are
// `unsigned long`, and a Display* is opaque to us.
using XDisplay = void;
using XID = unsigned long;
using XAtom = unsigned long;

constexpr int kPropModeReplace = 0;   // X.h
constexpr XAtom kXA_Cardinal = 6;     // Xatom.h

using PFN_XInternAtom = XAtom (*)(XDisplay*, const char*, int);
using PFN_XChangeProperty = int (*)(XDisplay*, XID, XAtom, XAtom, int, int,
                                    const unsigned char*, int);
using PFN_XFlush = int (*)(XDisplay*);
using PFN_XDeleteProperty = int (*)(XDisplay*, XID, XAtom);
using PFN_XDefaultRootWindow = XID (*)(XDisplay*);
using PFN_XGetWindowProperty = int (*)(XDisplay*, XID, XAtom, long, long, int, XAtom, XAtom*, int*,
                                       unsigned long*, unsigned long*, unsigned char**);
using PFN_XFree = int (*)(void*);

struct Xlib {
    void* handle = nullptr;
    PFN_XInternAtom InternAtom = nullptr;
    PFN_XChangeProperty ChangeProperty = nullptr;
    PFN_XFlush Flush = nullptr;
    PFN_XDeleteProperty DeleteProperty = nullptr;
    PFN_XDefaultRootWindow DefaultRootWindow = nullptr;
    PFN_XGetWindowProperty GetWindowProperty = nullptr;
    PFN_XFree Free = nullptr;
    bool ok = false;
};

Xlib& xlib() {
    static Xlib x = [] {
        Xlib r;
        r.handle = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
        if (!r.handle) {
            std::fprintf(stderr, "[overlay] no libX11.so.6 on this machine\n");
            return r;
        }
        r.InternAtom = reinterpret_cast<PFN_XInternAtom>(dlsym(r.handle, "XInternAtom"));
        r.ChangeProperty =
            reinterpret_cast<PFN_XChangeProperty>(dlsym(r.handle, "XChangeProperty"));
        r.Flush = reinterpret_cast<PFN_XFlush>(dlsym(r.handle, "XFlush"));
        r.DeleteProperty =
            reinterpret_cast<PFN_XDeleteProperty>(dlsym(r.handle, "XDeleteProperty"));
        r.DefaultRootWindow =
            reinterpret_cast<PFN_XDefaultRootWindow>(dlsym(r.handle, "XDefaultRootWindow"));
        r.GetWindowProperty =
            reinterpret_cast<PFN_XGetWindowProperty>(dlsym(r.handle, "XGetWindowProperty"));
        r.Free = reinterpret_cast<PFN_XFree>(dlsym(r.handle, "XFree"));
        r.ok = r.InternAtom && r.ChangeProperty && r.Flush && r.DeleteProperty &&
               r.DefaultRootWindow && r.GetWindowProperty && r.Free;
        if (!r.ok) std::fprintf(stderr, "[overlay] libX11 is missing a symbol\n");
        return r;
    }();
    return x;
}

bool g_active = false;

} // namespace

bool active() { return g_active; }

Under under(SDL_Window* window) {
    Xlib& x = xlib();
    if (!x.ok) return Under::Unknown;
    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    auto* dpy = static_cast<XDisplay*>(
        SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr));
    const auto own =
        static_cast<XID>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
    if (!dpy || !own) return Under::Unknown;
    XAtom type = 0;
    int format = 0;
    unsigned long count = 0, after = 0;
    unsigned char* data = nullptr;
    if (x.GetWindowProperty(dpy, x.DefaultRootWindow(dpy),
                            x.InternAtom(dpy, "GAMESCOPE_FOCUSED_WINDOW", 0), 0, 1, 0,
                            kXA_Cardinal, &type, &format, &count, &after, &data) != 0 ||
        !data)
        return Under::Unknown;
    const XID shown = count == 1 ? *reinterpret_cast<unsigned long*>(data) : 0;
    x.Free(data);
    return shown && shown != own ? Under::Program : Under::Nothing;
}

bool mark(SDL_Window* window, bool takeInput) {
    Xlib& x = xlib();
    if (!x.ok) return false;

    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    auto* dpy = static_cast<XDisplay*>(
        SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr));
    const auto xid =
        static_cast<XID>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
    if (!dpy || !xid) {
        std::fprintf(stderr, "[overlay] this is not an X11 window — gamescope's "
                             "overlay slots are X11 properties\n");
        return false;
    }

    auto set = [&](const char* name, unsigned long value) {
        const XAtom a = x.InternAtom(dpy, name, 0);
        x.ChangeProperty(dpy, xid, a, kXA_Cardinal, 32, kPropModeReplace,
                         reinterpret_cast<const unsigned char*>(&value), 1);
    };

    // THE SLOT THAT CAN HOLD THE PAD. See overlaywin.h for why it is not
    // GAMESCOPE_EXTERNAL_OVERLAY.
    set("STEAM_OVERLAY", 1);
    // Pause and Resume, in one property. With it set, keyboard and controller
    // come here and the GAME KEEPS THE SCREEN; cleared, input goes straight
    // back to the game.
    set("STEAM_INPUT_FOCUS", takeInput ? 1 : 0);
    set("GAMESCOPE_NO_FOCUS", 0);
    x.Flush(dpy);

    if (!g_active) {
        std::fprintf(stderr,
                     "[overlay] window 0x%lx marked STEAM_OVERLAY, input=%s\n",
                     xid, takeInput ? "ours" : "game's");
    }
    g_active = true;
    return true;
}

bool unmark(SDL_Window* window) {
    Xlib& x = xlib();
    if (!x.ok) return false;
    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    auto* dpy = static_cast<XDisplay*>(
        SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr));
    const auto xid =
        static_cast<XID>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
    if (!dpy || !xid) return false;
    for (const char* name : {"STEAM_OVERLAY", "STEAM_INPUT_FOCUS", "GAMESCOPE_NO_FOCUS"})
        x.DeleteProperty(dpy, xid, x.InternAtom(dpy, name, 0));
    x.Flush(dpy);
    g_active = false;
    std::fprintf(stderr, "[overlay] window 0x%lx is an ordinary window again\n", xid);
    return true;
}

} // namespace cab::overlaywin
