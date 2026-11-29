// Sinden's software runs only while a gun's aim is wanted (#575): the console
// starts each plugged-in gun's copy as a light-gun game loads or the
// calibration screen opens, and stops them as the game ends or the screen
// closes. And it tells lightgun.h, gun by gun, whether Sinden's software aims
// the gun now.
//
// WHY: one copy costs about a fifth of one thread and 50 to 60 MB all the time
// it runs (measured on the reference console, 2026-11-28), and nothing but a
// light-gun game and the calibration screen uses the aim. The gun's buttons,
// which the menus and the pause hold use in every game, are the gun's own and
// need no copy. docs/decisions/2026-11-28-sinden-runs-only-while-aimed.md.
//
// HOW: each copy is cabinetos-sinden@<the gun's serial port>.service
// (system_files/usr/lib/systemd/system/), started and stopped over D-Bus
// (unit.h); the polkit rule 70-cabinetos-sinden.rules lets the console's user
// do that and nothing more. The unit stops by itself when its gun's port goes
// (BindsTo=); a gun that comes back while its aim is wanted gets a fresh copy
// here, told from the one that left by its USB device number, which a replug
// changes. Only gun 1 and gun 2 get one: a third gun is never read
// (lightgun.h). A gun with no serial port, as a self-test's or a capture's, is
// left alone, its aim taken as it reports.
//
// SINDEN'S SOFTWARE TAKES ABOUT THREE SECONDS TO START ITS CAMERA: 2.65 s from
// its start to its camera streaming on the reference console (2026-11-28).
// Until then, and whenever it stops streaming, what the gun reports is old,
// so lightgun.h is told the gun is not aimed; it is aimed from the moment its
// camera streams (guncamera::streams). A light-gun game asks for its copies as
// it loads (App::restoreBeforeLoad, launch.cpp), so part of the three
// seconds passes behind the curtain.
//
// ON A THREAD OF ITS OWN: a D-Bus call can wait on systemd. It sleeps while
// nothing is wanted, and looks four times a second while something is.

#pragma once

namespace gunaim {

// Starts the thread, which first stops any copy a console before this one
// left running (one stopped in a light-gun game). Idempotent.
void start();

// Whether a gun's aim is wanted now: a light-gun game plays, paused or not,
// or the calibration screen is open. Told once a frame
// (App::followGunsInGame), and as a light-gun game loads.
void setWanted(bool wanted);

}  // namespace gunaim
