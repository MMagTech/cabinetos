// --firmware-test: each system's firmware in a folder of its own (firmware.h),
// and what a version before the folders left in `bios/` moved out of it with
// nothing lost, a start cut off halfway included. In a scratch root, with no
// server, no emulator and no screen.

#include "firmware.h"

#include "fileio.h"
#include "storage.h"

#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace firmware {
namespace {

std::string text(const std::string& path) {
    const std::vector<uint8_t> b = cab::readBytes(path);
    return std::string(b.begin(), b.end());
}

void put(const std::string& path, const std::string& what) {
    storage::makeDirs(path.substr(0, path.find_last_of('/')));
    cab::writeBytes(path, what);
}

bool isLink(const std::string& path) {
    struct stat st;
    return ::lstat(path.c_str(), &st) == 0 && S_ISLNK(st.st_mode);
}

ino_t inode(const std::string& path) {
    struct stat st;
    return ::stat(path.c_str(), &st) == 0 ? st.st_ino : 0;
}

}  // namespace

int test() {
    bool ok = true;
    auto check = [&](bool good, const char* what) {
        std::printf("  %-5s %s\n", good ? "ok" : "FAIL", what);
        ok = ok && good;
    };
    char base[] = "/tmp/cabinetos-firmware-XXXXXX";
    if (!::mkdtemp(base)) return 1;
    const std::string root = base;
    storage::setRoot(root + "/new");
    const std::string bios = storage::biosDir(), sys = storage::systemDir();

    std::printf("a new console\n");
    check(storage::ensureTree(nullptr) && storage::exists(bios) && storage::exists(sys) &&
              files().empty(),
          "starts with both folders there and nothing in them");

    std::printf("one an earlier version filled\n");
    storage::setRoot(root + "/old");
    const std::string b = storage::biosDir(), s = storage::systemDir();
    put(b + "/dc/dc_nvmem.bin", "the clock\n");
    put(b + "/dc/dc_boot.bin", "boot\n");
    put(b + "/dc_boot.bin", "boot\n");
    put(b + "/firmware.zip", "the Switch's\n");
    put(b + "/saturn_bios.bin", "saturn\n");
    put(b + "/mine.bin", "put there by hand\n");
    const ino_t shown = inode(b);
    // A start cut off after its first entries: the folder it was filling.
    put(s + ".new/dc_boot.bin", "boot\n");
    ::unlink((b + "/dc_boot.bin").c_str());
    check(storage::ensureTree(nullptr) && text(s + "/dc/dc_nvmem.bin") == "the clock\n" &&
              text(s + "/dc_boot.bin") == "boot\n" && text(s + "/mine.bin") == "put there by hand\n" &&
              !storage::exists(s + ".new"),
          "has it all where the emulators look now, a start cut off halfway carried on");
    check(inode(b) == shown && filesOf("dc").empty() && !storage::exists(b + "/dc"),
          "and bios/ is the same folder, for File access, with nothing left in it");
    check(named("firmware.zip") == s + "/firmware.zip",
          "with no server since, an emulator is still given what was there");

    std::printf("sorted by what RomM lists\n");
    adopt("dc", "dc_boot.bin", 5);
    adopt("Sega Saturn", "saturn_bios.bin", 7);
    adopt("switch", "firmware.zip", 13);
    adopt("ps4", "firmware.zip", 13);
    check(text(b + "/dc/dc_boot.bin") == "boot\n" && text(b + "/Sega Saturn/saturn_bios.bin") == "saturn\n",
          "each file goes in its system's folder, named as RomM's is");
    check(isLink(s + "/dc_boot.bin") && text(s + "/dc_boot.bin") == "boot\n" &&
              text(s + "/dc/dc_nvmem.bin") == "the clock\n",
          "the built-in emulators still find it, and their own files beside it");
    check(text(b + "/switch/firmware.zip") == "the Switch's\n" &&
              !storage::exists(b + "/ps4/firmware.zip"),
          "a file goes to one system, and the next with that name fetches its own");
    adopt("psx", "mine.bin", 99);
    check(!isLink(s + "/mine.bin") && !storage::exists(b + "/psx"),
          "one that is not the size RomM says is not taken, and makes no folder");

    std::printf("two systems with a file of one name\n");
    put(b + "/ps4/firmware.zip", "the PS4's\n");
    const std::vector<std::string> all = files();
    check(all == std::vector<std::string>{s + "/mine.bin", b + "/Sega Saturn/saturn_bios.bin",
                                          b + "/dc/dc_boot.bin", b + "/ps4/firmware.zip",
                                          b + "/switch/firmware.zip"},
          "both are there, each file once, and no emulator's own link counted");
    put(b + "/FBNEO/neogeo.zip", "FinalBurn Neo's\n");
    put(b + "/MAME/neogeo.zip", "MAME's\n");
    linkForCores("FBNEO");
    const bool first = text(s + "/neogeo.zip") == "FinalBurn Neo's\n";
    linkForCores("MAME");
    check(first && text(s + "/neogeo.zip") == "MAME's\n" &&
              text(b + "/FBNEO/neogeo.zip") == "FinalBurn Neo's\n",
          "the built-in emulators are given the one of the system being played");
    put(s + "/old.bin", "an old copy\n");
    put(b + "/gba/old.bin", "RomM's\n");
    check(named("old.bin") == b + "/gba/old.bin" && files().size() == all.size() + 3,
          "a copy an earlier version left is hidden by the one in a folder");
    linkForCores("gba");
    check(text(s + "/old.bin") == "RomM's\n" && !storage::exists(s + "/old.bin.new"),
          "in the place of an old copy too");
    check(!placeForCores("dc", b + "/gba/old.bin") && text(s + "/dc/dc_nvmem.bin") == "the clock\n",
          "but never of an emulator's own folder");

    std::printf("a file loose in bios/\n");
    put(b + "/gba_bios.bin", "by hand\n");
    check(storage::ensureTree(nullptr) && text(s + "/gba_bios.bin") == "by hand\n" &&
              !storage::exists(b + "/gba_bios.bin") &&
              text(b + "/ps4/firmware.zip") == "the PS4's\n",
          "is where the emulators look at the next start, and the folders stay");

    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::printf("\n%s\n", ok ? "all of it holds" : "FAILED");
    return ok ? 0 : 1;
}

}  // namespace firmware
