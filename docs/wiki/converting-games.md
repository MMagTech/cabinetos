# Converting games

Most games play as they are. The ones here need converting first, on a
computer or by RomM. The console never changes the files in your library.

| System | You have | The console plays |
|---|---|---|
| [PlayStation 4](#playstation-4) | `.pkg`, or the game's folder | `.zar` |
| [Wii U](#wii-u) | the game's folder | `.wua` |
| [Disc games](#disc-games) | `.cue` and `.bin`, or `.gdi` | `.chd` (optional for most) |
| [Switch, 3DS and PSP](#switch-3ds-and-psp) | `.nsz`, `.xcz`, `.cia`, `.zso` | RomM converts them for you |
| [Chihiro and OpenBOR](#chihiro-and-openbor) | see their own pages | `.bin`, `.zip` |

Every format each system plays is in
[Systems, formats and BIOS](systems.md#every-system).

## PlayStation 4

Already a `.zar`? Put it in RomM and scan. There is nothing to convert.

### From a .pkg

1. Install [Python](https://www.python.org/downloads/).
2. Open [shadps4_pkg_to_zar](https://github.com/aderumier/shadps4_pkg_to_zar),
   choose **Code**, then **Download ZIP**, and unzip it.
3. Open a terminal in that folder. **On a Mac or Linux,** type these two
   lines first: `python3 -m venv env`, then `source env/bin/activate`.
4. Type `pip install zstandard cryptography`.
5. Type `python pkgtozar.py` followed by the game's `.pkg`. You can drag the
   file into the window to type its path. The `.zar` appears beside the `.pkg`.
6. Put the `.zar` in RomM and scan.

Next time, only steps 5 and 6 are needed. On a Mac or Linux, type
`source env/bin/activate` again first.

### From a game folder

This is what you have if you followed shadPS4's own guide.

1. **On Windows,** download `zarchive.exe` from
   [ZArchive](https://github.com/Exzap/ZArchive/releases). There is no
   ready-made one for a Mac or Linux.
2. Find the folder with `sce_sys` directly inside it, and drag it onto
   `zarchive.exe`. The `.zar` appears beside the folder.
3. Name the `.zar` after the game, so RomM can recognise it. Put it in RomM
   and scan.

### Updates and DLC

- **An update:** convert its `.pkg` by itself, the same way, and put the
  `.zar` in the game's `update` folder. Give the converter the game and the
  update together and it makes one `.zar` of both, which plays as it is.
- **DLC:** the converter makes a folder of each one, not a `.zar`. Look in
  `addcont`, then the game's ID (`CUSA` and five numbers): each folder there is
  one DLC. Turn each into a `.zar` as [above](#from-a-game-folder), never the
  whole `addcont` folder, and put them in the game's `dlc` folder.

Where the two folders go is in
[Game updates and DLC](game-updates-and-dlc.md).

## Wii U

[Cemu](https://cemu.info), on a computer, makes the `.wua`.

1. In Cemu, choose **File**, then **Install game title, update or DLC**. Pick
   the game's folder: the one with `code`, `content` and `meta` inside it.
2. Do the same with the folders of its update and its DLC, if you have them.
3. Choose **Tools**, then **Title Manager**. Right-click the game and choose
   **Convert to compressed Wii U archive (.wua)**. Cemu lists what it found: the
   game, its update and its DLC all go in the one file.
4. Put the `.wua` in RomM and scan.

## Disc games

A `.chd` is one smaller file in place of a `.cue` and its `.bin` files. It suits
PlayStation, PlayStation 2, Saturn, Dreamcast, Sega CD, TurboGrafx-CD, 3DO and
Philips CD-i. Most of them play a `.cue` and `.bin` too; a PlayStation 2 game
has to be a `.chd` or an `.iso`.

1. Get `chdman`. It comes with [MAME](https://www.mamedev.org/release.html) on
   Windows, in Homebrew's `rom-tools` on a Mac, and in `mame-tools` on Ubuntu
   and Debian.
2. Open a terminal in the game's folder and type
   `chdman createcd -i "Game.cue" -o "Game.chd"`, with the game's own name. For
   a Dreamcast game, give it the `.gdi`.
3. Put the `.chd` in RomM and scan.

A PlayStation 2 `.iso` plays as it is. To make it smaller, type `createdvd` in
place of `createcd`. A game on several discs is one `.chd` for each disc: see
[Games on several discs](discs.md).

## Switch, 3DS and PSP

RomM converts `.nsz`, `.xcz`, `.cia` and `.zso` by itself as the console
downloads the game, once that is turned on: see
[Games RomM converts](romm.md#games-romm-converts).

## Chihiro and OpenBOR

- **Chihiro:** each game's disc and key are joined into one `.bin`: see
  [Chihiro](arcade.md#chihiro).
- **OpenBOR:** a 7z, a RAR or a folder is packed again as a zip: see
  [OpenBOR](openbor.md).

## Games that must be decrypted

A **Nintendo 3DS** cartridge dump and a **PlayStation 3** `.iso` have to be
decrypted already. The console can't do it.
