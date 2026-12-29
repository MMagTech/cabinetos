// RomM's firmware on this console: each system's files in a folder of their
// own, and how the emulators find them.
//
// `bios/<RomM's folder>/` holds what RomM lists for that system and nothing
// else, so two systems can each have a `firmware.zip`, and what a console has
// for a system is seen by opening one folder. The built-in emulators read one
// folder for all of them and write their own files into it
// (storage::systemDir): a system's files are linked there as its games start.
// The emulators run as programs are given files by the console, which looks
// through every system's folder (files) and tells them by what they are.
//
// Decided in docs/decisions/2026-12-29-bios-folder-per-system.md.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace firmware {

// `bios/<platform>`, by RomM's `fs_slug` as roms/ and cache/ are. Not made
// here: a system with no firmware has no folder.
std::string dir(const std::string& platform);

// One file RomM lists for a platform, brought into its folder from where a
// version before the folders left it (storage::ensureTree moved that to the
// system directory), when it is there at RomM's size. A link stays behind, so
// a game that is running keeps the file. Nothing is asked of RomM, and a file
// already in the folder is left alone. Any thread.
void adopt(const std::string& platform, const std::string& fileName, int64_t sizeBytes);

// Every file in the platform's folder, by its path, in name order.
std::vector<std::string> filesOf(const std::string& platform);

// The system directory's `name` made a link to `target`, in one step. Unlike
// storage::pointAt it takes the place of a real file: one there is a copy of
// RomM's that a version before the folders put there.
bool placeForCores(const std::string& name, const std::string& target);

// Every file of the platform's put in the system directory that way, for the
// built-in emulators.
void linkForCores(const std::string& platform);

// Every system's files, by their paths, for the emulators run as programs:
// first those still where a version before the folders left them (played with
// no server since), then each folder's. One of the same name in a folder hides
// the older one.
std::vector<std::string> files();

// The one of them with this name, or empty.
std::string named(const std::string& fileName);

// --firmware-test: the folders, and an earlier version's files moved into
// them, in a scratch root with no server (firmware_test.cpp).
int test();

}  // namespace firmware
