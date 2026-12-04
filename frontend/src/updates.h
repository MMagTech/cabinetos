#pragma once
// A GAME'S UPDATES AND DLC (#181): which of its files on RomM they are, where
// they go in the game's folder, and dropping the ones the server no longer
// lists. Only RomM's documented layout counts: the game's folder with
// `update/` and `dlc/` inside, which RomM files as category "update" and
// "dlc" whatever the files are named (MMagTech 2026-11-24). Only the systems
// whose emulator takes them: Switch, PS3 and Xbox 360. If they are on the
// server, the console uses them, always the newest (MMagTech 2026-12-04).
// What each emulator needs done with them is in its own file
// (standalone_eden.cpp, standalone_rpcs3.cpp, standalone_xenia.cpp).

#include <string>
#include <vector>

#include "romm_types.h"

namespace updates {

// Whether the console fetches updates and DLC for games of this platform
// (RomM's slug: "switch", "ps3", "xbox360").
bool handles(const std::string& platformSlug);

// The game's update and DLC files among everything RomM lists for it, or
// none on a platform the console does not handle them for.
std::vector<romm::RomFile> of(const std::vector<romm::RomFile>& files,
                              const std::string& platformSlug);

// Where one goes, relative to the game's folder: "update/<name>" or
// "dlc/<name>", the name made safe as every file the console writes.
std::string place(const romm::RomFile& f);

// THE ONES THE SERVER NO LONGER LISTS, removed from `update/` and `dlc/` in
// the game's folder: the console follows RomM, as it does for games. Only
// regular files are touched (an installed PS3 update is a folder elsewhere
// and stays). Returns what it removed, as "update/<name>".
std::vector<std::string> dropGone(const std::string& entry,
                                  const std::vector<romm::RomFile>& listed);

}  // namespace updates
