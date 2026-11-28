#!/usr/bin/env python3
"""Which home games take a light gun, and which gun, from Batocera's list, as the console reads it.

WHAT IT IS FOR. A home system's gun game gets the gun on the port the game
reads it from, as the device the game was made for (#575, frontend/src/lightgun.h).
Most emulators know nothing of which games those are: PCSX ReARMed and Snes9x,
read at our pins, keep no list of gun games and plug in a pad unless told
otherwise. Issue #575 ("to decide before building", 2) names Batocera's list
as the one to read at a pin.

WHERE IT COMES FROM. Batocera's EmulationStation, resources/gamesdb.xml
(https://github.com/batocera-linux/batocera-emulationstation), MIT; credited
in docs/LICENCES.md. Read at the commit PIN below, the one the NES and
Master System work read too. Batocera finds a game in it by its name in
lower-case letters and digits, with anything in brackets left out, either
equal to an id or holding one (its MameNames::isLightgun); the console does
the same (frontend/src/lightgungames.cpp).

WHAT IT WRITES, frontend/data/light-gun-games.txt: one line per game that
takes a gun, in the home systems the console plays:

    <system> <id> <gun> [<key>=<value> ...]

<system> is Batocera's name for it (psx, snes, ...), <id> Batocera's game id,
<gun> the list's type ("justifier", "macsrifle", ...) or "gun" where it names
none, and then every other attribute the list gives the game's gun, as it
gives it (reversedbuttons=true). The list says a game takes a gun, not that
it needs one (#575 rule 8).

Left out: arcade, whose games' guns come from each emulator's own list
(cores/arcade-sets.sh); Wii, whose Wii Remotes play its gun games; and
systems the console has no emulator for.

Usage: tools/light-gun-games.py [gamesdb.xml]   (downloads it at PIN without one)
"""

import sys
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path

PIN = "7772b79f70ee6bb9fa55e1009982ec69ed0f438c"
URL = ("https://raw.githubusercontent.com/batocera-linux/batocera-emulationstation/"
       f"{PIN}/resources/gamesdb.xml")

# Batocera's names for the home systems the console plays that have gun games
# in the list.
SYSTEMS = {"3do", "dreamcast", "mastersystem", "megacd", "megadrive", "nes", "ps2", "psx",
           "saturn", "snes"}

OUT = Path(__file__).resolve().parent.parent / "frontend" / "data" / "light-gun-games.txt"


def load(argv):
    if len(argv) > 1:
        return Path(argv[1]).read_bytes()
    req = urllib.request.Request(URL, headers={"User-Agent": "CabinetOS tools/light-gun-games.py"})
    with urllib.request.urlopen(req, timeout=120) as r:
        return r.read()


def main(argv):
    root = ET.fromstring(load(argv))
    rows = set()
    for system in root.findall("system"):
        for name in (system.get("id") or "").split(","):
            name = name.strip()
            if name not in SYSTEMS:
                continue
            for game in system.findall("game"):
                gid = (game.get("id") or "").strip()
                gun = game.find("gun")
                if not gid or gid == "default" or gun is None:
                    continue
                if not gid.isalnum() or gid != gid.lower():
                    sys.exit(f"{name} {gid}: an id the console's names cannot equal")
                words = [name, gid, gun.get("type", "gun")]
                words += [f"{k}={v}" for k, v in sorted(gun.attrib.items()) if k != "type"]
                if any(" " in w or not w for w in words):
                    sys.exit(f"{name} {gid}: a word with a space in it")
                rows.add(" ".join(words))
    with OUT.open("w") as f:
        f.write(f"# Batocera's EmulationStation resources/gamesdb.xml at {PIN}\n")
        f.write("# (https://github.com/batocera-linux/batocera-emulationstation), MIT.\n")
        f.write("# Made by tools/light-gun-games.py; regenerate rather than edit.\n")
        for row in sorted(rows):
            f.write(row + "\n")
    print(f"wrote {OUT} ({len(rows)} games)")


if __name__ == "__main__":
    main(sys.argv)
