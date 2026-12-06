# Systems, formats and BIOS

CabinetOS plays **35 systems**, from the Atari 2600 to the Xbox 360, Switch,
PS3, Wii U and PS Vita. Everything comes from your RomM server: games, BIOS, firmware
and keys. CabinetOS ships none of them.

## How the console finds your games

- **One Library tile per RomM platform.** The console matches RomM's platform
  slug (the left column below). The tile's name is RomM's own name for the
  platform. Every arcade folder is one tile, **Arcade** ([Arcade](arcade.md)).
- **A platform the console cannot play gets no tile.** Its games still show in
  Search and in collections.
- **A tile whose emulator is still being set up is greyed**, with *Emulator not
  installed*. Eden (Switch) and xemu (Xbox) come from Flathub on the first boot
  with internet, so they can take a few minutes to appear. RomM on your own
  network is not enough for these two.

## How BIOS, firmware and keys reach the console

Put them in RomM as **firmware for that platform** (in RomM's library, the
`bios/<platform>/` folder; see [RomM's documentation](https://docs.romm.app)).
Then do nothing: every launch asks RomM for that platform's firmware and
downloads anything new into the console's shared BIOS folder.

- Files already on the console at the same size are not fetched again.
- For the systems marked **any name** below, the console recognises the file by
  its size or contents and copies it under the name the emulator expects. The
  names given are the usual ones.
- Offline, the console uses what it already has.
- When a required BIOS is missing, the game does not start and the screen says
  so, for example *No Sega Saturn BIOS on the server*. For Switch, PS3 and
  Xbox it says *keys*, *firmware* or *BIOS*. For an arcade game it names the
  folder the BIOS goes in, for example *No Naomi BIOS on the server*.

## File formats in short

- **Single files play as they are**, whatever their extension: `.chd`, `.rvz`,
  `.iso`, `.sfc` and so on.
- **Zip, 7z, rar and gz are unpacked** before the game starts, except for
  arcade, Dreamcast, GameCube, Wii and Saturn, which are handed the archive
  unopened. **Do not zip Dreamcast, GameCube, Wii or Saturn discs**: use CHD
  for Dreamcast and Saturn, RVZ or ISO for GameCube and Wii.
- **CD systems: prefer CHD.** A zipped cue/bin set works when the `.cue` comes
  first in the archive.
- **A game on several discs is one folder in RomM**, every disc in it:
  `Game (Disc 1).chd`, `Game (Disc 2).chd`. The console fetches them all, keeps
  one save for the game, and changes discs from the pause menu. Discs are
  ordered by the `(Disc N)` in their names. Loose discs are separate games.
  This works on PlayStation, Saturn, Dreamcast, Sega CD, 3DO and GameCube: see
  [Games on several discs](discs.md).

## Every system

| System | RomM slug | Emulator | Formats | BIOS, firmware or keys |
|---|---|---|---|---|
| 3DO | `3do` | Opera | iso, bin, chd, cue | **Required:** `panafz10.bin` (1 MB, any name) |
| Arcade | `arcade`, `mame`, `mame-advmame`, `fbneo`, `fba`, `cps1`, `cps2`, `cps3`, `neogeomvs`, `neogeoaes`, `naomi`, `naomi2`, `naomigd`, `atomiswave`, `gaelco`, `stv`, `model2`, `model3` | FinalBurn Neo, MAME 2003-Plus, MAME 0.289, Flycast, sm2-emu, Supermodel | zip, 7z | Naomi and Atomiswave: their BIOS zips. See [Arcade](arcade.md) |
| Arcade: Sega Chihiro | `chihiro`, or any arcade folder above | xemu-chihiro | bin, one converted file per game | **Required:** `chihiro.zip` and `seganetw.zip`. See [Arcade](arcade.md#chihiro) |
| Arcade: Sega Lindbergh (experimental) | `lindbergh` | Linux Loader | each game's hard drive folder as a zip or 7z (or as the folder) | None. See [Arcade](arcade.md#lindbergh) |
| Arcade: Windows Arcade (very experimental) | `teknoparrot` | windowsarcadeloader | each game's folder as a zip or 7z (or as the folder), with its `.windowsloader` file | **Required:** `windows-arcade-files.tar`, which CabinetOS's script makes, as TeknoParrot's firmware. See [Arcade](arcade.md#windows-arcade) |
| Atari 2600 | `atari2600` | Stella 2014 | a26, bin | None |
| Atari 7800 | `atari7800` | ProSystem | a78, bin | None |
| Dreamcast | `dc` | Flycast | chd, cdi, gdi, cue, m3u | Optional: `dc_boot.bin` (2 MB, any name). Without it Flycast uses its own. |
| Game Boy | `gb` | Gambatte | gb, dmg | None |
| Game Boy Color | `gbc` | Gambatte | gbc | None |
| Game Boy Advance | `gba` | mGBA | gba | Optional: `gba_bios.bin` |
| Game Gear | `gamegear` | Genesis Plus GX | gg | None |
| Genesis / Mega Drive | `genesis` | Genesis Plus GX | md, gen, smd, bin | None |
| Master System | `sms` | Genesis Plus GX | sms | None |
| Sega 32X | `sega32` | PicoDrive | 32x, bin | None |
| Sega CD | `segacd` | Genesis Plus GX | chd, cue, iso | **Required:** `bios_CD_U.bin`, `bios_CD_E.bin` or `bios_CD_J.bin` (128 KB, any name) |
| Saturn | `saturn` | Beetle Saturn | chd, cue, ccd, toc, m3u | **Required:** `sega_101.bin` (Japan) or `mpr-17933.bin` (US and Europe) (512 KB, any name) |
| NES | `nes` | FCEUmm | nes, fds, unf, unif | None |
| SNES | `snes` | Snes9x | sfc, smc, swc, fig, bs, st | None |
| Nintendo 64 | `n64` | Mupen64Plus-Next | z64, n64, v64 | None |
| Nintendo DS | `nds` | melonDS | nds, dsi, ids | Optional: `bios7.bin`, `bios9.bin`, `firmware.bin` |
| Nintendo 3DS | `3ds` | Azahar | decrypted 3ds, cci, cxi or 3dsx, or the compressed zcci, zcxi, z3dsx | None. See [Nintendo 3DS](#nintendo-3ds) |
| GameCube | `ngc` | Dolphin | rvz, iso, gcz, ciso, wia, gcm | None |
| Wii | `wii` | Dolphin | rvz, iso, wbfs, wia, ciso, wad | None. See [Wii](#wii-and-wii-u) |
| Wii U | `wiiu` | Cemu | wua | None (a `.wua` is already decrypted) |
| Switch | `switch` | Eden | nsp, xci | **Required:** `prod.keys`. Optional: `title.keys`, and a firmware zip (any zip with *firmware* in its name) |
| Neo Geo Pocket Color | `neo-geo-pocket-color` | Beetle NGP | ngp, ngc, ngpc | None |
| PlayStation | `psx` | PCSX ReARMed | chd, cue, bin, pbp, m3u, img, iso | Optional: `scph5501.bin` (or `scph5500`, `scph5502`, `scph1001`, `scph7001`, `scph101`). Without one it uses its own. |
| PlayStation 2 | `ps2` | PCSX2 | chd, iso | **Required:** a PS2 BIOS dump, for example `SCPH-70012.bin` (any name). With several, each game uses the one for its region, else a USA one |
| PSP | `psp` | PPSSPP | iso, cso, chd, pbp | None |
| PlayStation Vita | `psvita` | Vita3K | zip or vpk, with its licence inside (NoNpDrm) | **Required:** both of Sony's files: the system software (`PSVUPDAT.PUP`) and the font package (Sony names it `PSP2UPDAT.PUP`), any names. See [PlayStation Vita](#playstation-vita) |
| PlayStation 3 | `ps3` | RPCS3 | decrypted iso, or pkg | **Required:** `PS3UPDAT.PUP` (installed once). A PKG game also needs its `.rap` licence in the same RomM game folder, and a game that comes as a trial needs its unlock key, a small `.pkg`, there too. Updates and DLC in the game's `update` and `dlc` folders install when you press Play, each DLC with its `.rap` licence beside it ([Updates and DLC](#updates-and-dlc)). |
| TurboGrafx-16 | `tg16` | Beetle PCE Fast | pce | None |
| TurboGrafx-CD | `turbografx-cd` | Beetle PCE Fast | chd, cue, ccd | **Required:** `syscard3.pce` (256 KB, any name) |
| Vectrex | `vectrex` | vecx | vec, bin | None |
| Virtual Boy | `virtualboy` | Beetle VB | vb, vboy | None |
| Xbox | `xbox` | xemu | iso, xiso | **Required:** the MCPX boot ROM (512 bytes, for example `mcpx_1.0.bin`) and a flash BIOS (256 KB, 512 KB or 1 MB), recognised by contents, any names |
| Xbox 360 | `xbox360` | Xenia | iso, xex, zar, LIVE and CON packages | None |

## Wii and Wii U

- A Wii game that takes a **Classic Controller** gets one on every pad. One that
  takes a **GameCube pad** gets that. Anything else needs a real **Wii Remote**
  (see [Controllers](controllers.md#wii-remotes)) and is greyed while no Remote
  is on: *Turn on a Wii Remote*, or *Needs a Wii Remote* when none is paired.
  A game that requires MotionPlus is greyed with *Needs MotionPlus* until a
  TechKen Remote is paired, and plays while one is on: Nintendo's own Remotes
  cannot use MotionPlus here.
- Your Miis from the Mii Channel are copied into every Wii game.
- Wii U games that need a Wii Remote or the GamePad are greyed: *Needs a Wii
  Remote*, *Needs a Wii U GamePad*.
- **Tilting the GamePad:** with a controller that has motion sensors (PS4,
  PS5, Switch), player 1 tilts or turns it where a game asks you to move the
  GamePad. See [Motion](controllers.md#motion).

## Nintendo DS

- **The two screens one above the other.** Click L3 for the top screen alone,
  again for the bottom screen alone, and again for both. Every game starts
  with both.
- **Touch screen:** the right stick moves a pointer on the touch screen and
  pressing it (R3) touches.
- **The lid:** hold **R2** to close it, for the few games that ask for it.
- **Save states, rewind and fast forward** all work.

## Nintendo 3DS

- **Decrypted cartridge dumps play.** An encrypted dump does not, and says
  *Encrypted 3DS games can't be played*.
- **`.cia` files do not show on the console.** One inside an archive says
  *3DS CIA files can't be played*.
- **Updates and DLC do not play yet**: they come as `.cia` files.
- **The two screens side by side**, the top screen on the left. Click L3 for
  the top screen alone, again for the bottom screen alone, and again for
  both. Every game starts with both.
- **Touch screen:** the right stick moves a pointer on the touch screen and
  pressing it (R3) touches. The right stick is the New 3DS's C-stick too.
- **Save states and fast forward, no rewind.** A 3DS state may not load
  after an update changes the emulator: *Couldn't load that state*. Saves
  are not affected.
- **Games get no internet.** The emulated 3DS has no connection, so online
  features and downloads inside games do not work.

## PlayStation Vita

- **Played as a PlayStation TV.** Each controller is its own player, and
  games that support the PS TV get L2, R2, L3 and R3.
- **The first Play installs** the firmware (once per console) and the game.
  Installing takes about twice the game's size on the drive while it runs. A
  removed game takes its install with it.
- **The touch screen:** hold **L3** for half a second to show two dots; hold
  it again to hide them. The **left stick** moves the white dot and **L2**
  touches with it: hold L2 and move to drag. Move the **right stick** for a
  red dot, which **R2** touches with; hiding the dots puts it away until you
  move the right stick again. While the dots show, the sticks, L2 and R2 work
  them and every other button goes to the game. A click of L3 still goes to
  the game.
- **Tilting the Vita:** with a controller that has motion sensors (PS4, PS5,
  Switch), player 1 tilts or turns it where a game asks you to move the Vita.
  Other players' controllers do not tilt it. See
  [Motion](controllers.md#motion).
- **What a PS TV could not do, the console cannot either:** the rear touch
  pad and the camera. A game that needs them may stop where it does. Sony
  kept those games off the PS TV.
- **No save states**, fast forward or rewind. Saves sync with your server. A
  real Vita's saves do not load.
- **Updates and DLC do not play yet.** Games get no internet.

## Updates and DLC

Switch, PlayStation 3 and Xbox 360 games play with their updates and DLC,
straight from your RomM server. Other systems play the game alone.

**Putting them in RomM.** Use RomM's own layout: the game in a folder of
its own, with an `update` folder and a `dlc` folder inside it, then scan.

```
roms/switch/Some Game/
    Some Game.nsp
    update/
        Some Game v1.5.nsp
    dlc/
        Some DLC.nsp
roms/ps3/Rock Band 3/
    Rock Band 3 (USA).iso
    dlc/
        song pack.pkg
        UP8802-BLUS30463_00-RBSONGPACK000001.rap
```

- **The names do not matter.** The console reads each file to see which
  game, which edition and which version it is.
- **The newest update and every DLC.** The console always uses the newest
  update made for the game and every DLC. There is no setting: if it is in
  RomM, it is used.
- **Switch:** `.nsp` or `.xci` only. Keep updates and DLC as their own
  files rather than one bundle: a bundle replaced by a newer one is a
  different file, and RomM no longer connects the game to its saves until
  the old one is back.
- **PlayStation 3:** put each DLC's `.rap` licence beside it in `dlc`. A
  disc game keeps its `.iso`; its updates and DLC install beside it.

**Saves.** The console plays your current save with whatever updates and
DLC RomM has. Take an update away and a save made with it may not load: put
the update back.

**A wrong file?** Remove it from RomM, scan, and press Play. The console
follows the server: a removed file is gone from the game at the next Play,
and a PlayStation 3 game installs itself again from what is left.

**Is it in?** The game shows it: most show their version on the title
screen or main menu, and DLC appears where it belongs (new songs, maps or
characters). Nothing about updates or DLC shows on the console's own
screens. A [diagnostic report](troubleshooting.md#reporting-a-problem) has
a part, *Game updates and DLC*: for each of these games played lately,
every file at its last Play, used or left out and why: another game, another edition, an older
update, a file it cannot read, or what RPCS3 said when it refused one.

## Not supported

- **Game & Watch** is left out on purpose: the games are too small to play on a
  television.
- Platforms not in the table above (for example Jaguar, ColecoVision) get no
  tile.

## What works where

| | Save states, rewind, fast forward | Screen looks | Achievements |
|---|---|---|---|
| 2600 to Saturn, N64, Dreamcast, PS1, PSP, DS (built-in emulators) | Yes | Most | Yes |
| PS2 | No | No | Yes |
| GameCube, Wii | No | No | Yes |
| 3DS | States and fast forward; no rewind | No | No |
| Arcade, in the built-in emulators | Yes | Yes | Where FinalBurn Neo or Flycast plays the game |
| Switch, PS3, Xbox, Xbox 360, Wii U, PS Vita, Model 2, Model 3, Chihiro, Lindbergh and Windows Arcade | No | No | No |

Saves sync for every system. See [Saves, states and sync](saves.md).
