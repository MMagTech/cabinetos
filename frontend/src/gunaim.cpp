#include "gunaim.h"

#include "guncamera.h"
#include "lightgun.h"
#include "unit.h"

#include <dirent.h>

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace gunaim {
namespace {

// NEVER DESTROYED, as powerprofile.cpp's: the worker is detached and waits on
// gWake while nothing is wanted, and destroying a condition variable somebody
// waits on blocks in glibc, so the console's exit hung on it (2026-11-28, the
// reference console; the light gun reader then woke into freed memory).
std::mutex& gLock = *new std::mutex;
std::condition_variable& gWake = *new std::condition_variable;
bool gWanted = false;   // under gLock
std::once_flag gStarted;

constexpr auto kLookEvery = std::chrono::milliseconds(250);

std::string firstLine(const std::string& path) {
    std::ifstream in(path);
    std::string s;
    std::getline(in, s);
    return s;
}

std::string unitOf(const std::string& tty) { return "cabinetos-sinden@" + tty + ".service"; }

// The gun's serial port, "ttyACM<N>", under one of its USB device's
// interfaces, as the launcher takes it (cabinetos-sinden); empty until the
// kernel has made it, and for a gun with none.
std::string ttyOf(const std::string& usb) {
    std::string found;
    DIR* d = ::opendir(usb.c_str());
    if (!d) return {};
    while (dirent* e = ::readdir(d)) {
        const std::string iface = e->d_name;
        if (iface.find(':') == std::string::npos) continue;
        DIR* t = ::opendir((usb + "/" + iface + "/tty").c_str());
        if (!t) continue;
        while (dirent* p = ::readdir(t)) {
            const std::string name = p->d_name;
            if (name.rfind("ttyACM", 0) == 0) found = name;
        }
        ::closedir(t);
    }
    ::closedir(d);
    return found;
}

// A copy this console started: for which gun (its USB device, and the number
// the bus gave it then), on which port; whether its gun is aimed, and since
// when it has been as it is.
struct Copy {
    std::string usb, devnum, tty;
    bool aimed = false;
    bool lost = false;   // it was aimed, and is no longer
    std::chrono::steady_clock::time_point since;
};

// COPIES A CONSOLE BEFORE THIS ONE LEFT RUNNING: one that stopped in a
// light-gun game started them and never stopped them. Every Sinden gun's
// port, by its USB device's product as the launcher checks it.
void stopLeftovers() {
    DIR* d = ::opendir("/sys/class/tty");
    if (!d) return;
    while (dirent* e = ::readdir(d)) {
        const std::string tty = e->d_name;
        if (tty.rfind("ttyACM", 0) != 0) continue;
        if (firstLine("/sys/class/tty/" + tty + "/device/../product") != "SindenLightgun") continue;
        const std::string name = unitOf(tty);
        const std::string state = unit::state(name.c_str());
        if (state != "active" && state != "activating" && state != "reloading") continue;
        std::fprintf(stderr, "[gunaim] %s was left running (%s); stopping it\n", name.c_str(),
                     state.c_str());
        std::string why;
        unit::stop(name.c_str(), &why);
    }
    ::closedir(d);
}

// Nothing wanted: every copy this console started stops, and no gun with a
// serial port is aimed.
void stopAll(std::vector<Copy>& copies) {
    for (const Copy& c : copies) {
        std::string why;
        unit::stop(unitOf(c.tty).c_str(), &why);
    }
    copies.clear();
    for (int n = 0; n < lightgun::kMaxGuns; ++n) {
        const lightgun::Where w = lightgun::where(n);
        if (!w.usb.empty() && !ttyOf(w.usb).empty()) lightgun::setAimed(w.usb, false);
    }
}

// Wanted: a copy for each numbered gun that has none since it came, and each
// gun aimed while its camera streams.
void look(std::vector<Copy>& copies) {
    const auto now = std::chrono::steady_clock::now();
    std::vector<Copy> kept;
    for (int n = 0; n < lightgun::kMaxGuns; ++n) {
        const lightgun::Where w = lightgun::where(n);
        if (w.usb.empty()) continue;
        const std::string tty = ttyOf(w.usb);
        if (tty.empty()) continue;
        const std::string devnum = firstLine(w.usb + "/devnum");
        Copy c;
        for (Copy& old : copies) {
            if (old.usb != w.usb || old.devnum != devnum || old.tty != tty) continue;
            c = old;
            old.tty.clear();   // taken
        }
        if (c.tty.empty()) {
            c = Copy{w.usb, devnum, tty, false, false, now};
            // A start refused (no rule, no unit) is not tried again until the
            // gun comes again or the aim is wanted again: said once.
            std::string why;
            if (!unit::start(unitOf(tty).c_str(), &why))
                std::fprintf(stderr, "[gunaim] gun %d's copy of Sinden's software did not "
                                     "start: %s\n",
                             n + 1, why.c_str());
        }
        // A camera the console cannot find streams nothing it can see.
        const bool aimed = guncamera::streams(w.usb) == 1;
        lightgun::setAimed(w.usb, aimed);
        if (aimed != c.aimed) {
            const double s = std::chrono::duration<double>(now - c.since).count();
            if (aimed)
                std::fprintf(stderr, "[gunaim] gun %d is aimed: its camera streams, %.1f s after "
                                     "%s\n",
                             n + 1, s, c.lost ? "it stopped" : "its copy was asked for");
            else
                std::fprintf(stderr, "[gunaim] gun %d is not aimed: its camera stopped "
                                     "streaming\n",
                             n + 1);
            c.lost = !aimed;
            c.aimed = aimed;
            c.since = now;
        }
        kept.push_back(c);
    }
    // A copy whose gun is not numbered just now, its gun still on the bus, is
    // kept, to be stopped with the rest. A gun that left took its copy with
    // it (BindsTo= its port); one that came back is a new gun above.
    for (const Copy& old : copies)
        if (!old.tty.empty() && firstLine(old.usb + "/devnum") == old.devnum) kept.push_back(old);
    copies = std::move(kept);
}

void run() {
    stopLeftovers();
    std::vector<Copy> copies;
    bool was = false;
    for (;;) {
        bool wanted = false;
        {
            std::unique_lock<std::mutex> lk(gLock);
            if (was) gWake.wait_for(lk, kLookEvery, [&] { return !gWanted; });
            else gWake.wait(lk, [] { return gWanted; });
            wanted = gWanted;
        }
        if (wanted != was)
            std::fprintf(stderr, "[gunaim] %s\n",
                         wanted ? "a gun's aim is wanted: Sinden's software starts"
                                : "no gun's aim is wanted: Sinden's software stops");
        was = wanted;
        if (wanted) look(copies);
        else stopAll(copies);
    }
}

}  // namespace

void start() {
    std::call_once(gStarted, [] { std::thread(run).detach(); });
}

void setWanted(bool wanted) {
    std::lock_guard<std::mutex> lk(gLock);
    if (gWanted == wanted) return;
    gWanted = wanted;
    gWake.notify_one();
}

}  // namespace gunaim
