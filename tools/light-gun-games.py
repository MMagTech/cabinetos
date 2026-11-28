#!/usr/bin/env python3
"""Which home games take a light gun, from Batocera's list, as the console reads it.

WHAT IT IS FOR. In a light-gun game the console puts each Sinden gun into its
player's port in place of a pad (#575, frontend/src/lightgun.h). An arcade
game's gun comes from the arcade lists, but most home emulators know no gun
game of their own: Beetle Saturn has no list at all. #575 ("To decide before
building", 2) names this one: Batocera's, which says a game takes a gun, not
that it needs one, as #575 rule 8 wants.

WHERE IT COMES FROM. Batocera's resources/gamesdb.xml in
batocera-linux/batocera-emulationstation (MIT, licences/batocera-gamesdb.txt),
at the commit below and no other. Each <system> holds <game id="..."> entries;
a game with a <gun/> takes one. An id is a game's name as Batocera reads it
(lightgun_games.h says how), so the console matches it against RomM's name for
the game and its file's, by Batocera's own rule (MameNames.cpp, isLightgun).

WHAT IT WRITES, frontend/data/light-gun-games.txt: one line per gun game, the
RomM platform slug and Batocera's id, for the systems in SYSTEMS only: those
whose emulator the console hands a gun to and which know no gun game
themselves. A system is added here with its emulator's change.

Usage: tools/light-gun-games.py [gamesdb.xml]   (fetches it at COMMIT without one)
"""

import sys
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path

REPO = "batocera-linux/batocera-emulationstation"
COMMIT = "7772b79f70ee6bb9fa55e1009982ec69ed0f438c"
PATH = "resources/gamesdb.xml"

# Batocera's system id: RomM's platform slug for it (catalog.cpp's rows).
SYSTEMS = {
    "saturn": "saturn",
    "dreamcast": "dc",
    "3do": "3do",
    "ps3": "ps3",
}

OUT = Path(__file__).resolve().parent.parent / "frontend" / "data" / "light-gun-games.txt"


def load(argv):
    if len(argv) > 1:
        return Path(argv[1]).read_bytes()
    url = f"https://raw.githubusercontent.com/{REPO}/{COMMIT}/{PATH}"
    req = urllib.request.Request(url, headers={"User-Agent": "CabinetOS tools/light-gun-games.py"})
    with urllib.request.urlopen(req, timeout=120) as r:
        return r.read()


def main(argv):
    root = ET.fromstring(load(argv))
    rows = set()
    for system in root.findall("system"):
        # One <system> may name several, comma-separated, as Batocera reads it.
        for sid in (s.strip() for s in system.get("id", "").split(",")):
            slug = SYSTEMS.get(sid)
            if not slug:
                continue
            for game in system.findall("game"):
                gid = game.get("id", "")
                if gid and gid != "default" and game.find("gun") is not None:
                    rows.add((slug, gid))
    missing = sorted(set(SYSTEMS.values()) - {slug for slug, _ in rows})
    if missing:
        sys.exit(f"no gun game for {', '.join(missing)} in {PATH} at {COMMIT}")
    with open(OUT, "w") as f:
        f.write(f"# {PATH} at {COMMIT} (github.com/{REPO}, MIT).\n")
        f.write("# Made by tools/light-gun-games.py; regenerate rather than edit.\n")
        for slug, gid in sorted(rows):
            f.write(f"{slug} {gid}\n")
    print(f"wrote {OUT}: {len(rows)} games")


if __name__ == "__main__":
    main(sys.argv)
