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
| Pinball | `pinball` | Visual Pinball X | each table's folder (or a zip or 7z of it), with its one `.vpx` | None. A table that runs a real machine's ROM carries the ROM in its folder, in `pinmame/roms/`. If the folder also has the machine's memory file (`pinmame/nvram/<rom>.nv`, or `nvram/<rom>.nv` as older packs have it), each person's first game starts from a copy of it. See [Pinball](#pinball) |
| PlayStation | `psx` | PCSX ReARMed | chd, cue, bin, pbp, m3u, img, iso | Optional: `scph5501.bin` (or `scph5500`, `scph5502`, `scph1001`, `scph7001`, `scph101`). Without one it uses its own. |
| PlayStation 2 | `ps2` | PCSX2 | chd, iso | **Required:** a PS2 BIOS dump, for example `SCPH-70012.bin` (any name). With several, each game uses the one for its region, else a USA one |
| PSP | `psp` | PPSSPP | iso, cso, chd, pbp | None |
| PlayStation Vita | `psvita` | Vita3K | zip or vpk, with its licence inside (NoNpDrm) | **Required:** both of Sony's files: the system software (`PSVUPDAT.PUP`) and the font package (Sony names it `PSP2UPDAT.PUP`), any names. See [PlayStation Vita](#playstation-vita) |
| PlayStation 3 | `ps3` | RPCS3 | decrypted iso, or pkg | **Required:** `PS3UPDAT.PUP` (installed once). A PKG game also needs its `.rap` licence in the same RomM game folder, and a game that comes as a trial needs its unlock key, a small `.pkg`, there too. Updates and DLC in the game's `update` and `dlc` folders install when you press Play, each DLC with its `.rap` licence beside it ([Game updates and DLC](game-updates-and-dlc.md)). |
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

## Pinball

Tables made for Visual Pinball X play in Visual Pinball X 10.9. Playing one
is like playing any other game here. Setting the tables out on the server
takes more than other systems do: that part is for the library's owner,
further down.

### Playing

- **Controls:** the flippers are **L2** and **R2**, or **L1** and **R1**.
  **A** launches the ball, and the right stick pulls the plunger on tables
  that have one. Select puts in a coin, Start starts. **X** and **B** are
  the magna-saves on tables that have them, and **Y** buys an extra ball on
  tables that run no machine ROM. The left stick nudges, and nobody loses a
  ball for nudging. Players take turns, each on their own controller.
- **The first time you play a table that runs a real machine's ROM**, the
  console resets the machine for you behind the loading screen.
- **Saves:** your high scores, and all a machine remembers, are your own
  save and go to RomM when you leave, so your other consoles have them too.
  There are no save states.
- **The score** shows in the top-left corner: **Score** in
  [the pause menu](pause-menu.md) turns it on or off for each table. A
  video pack's video plays top-right.
- **Quiet music and voices.** A table that runs a real machine's ROM plays
  the machine's sound at the machine's own volume, and some machines leave
  the factory quiet. The console turns the table's knocks down and the
  machine's sound up for every table, and that is all it does by itself.
  See Operator settings, below.
- **A table says *Couldn't start this game*.** Something in its folder on
  the server is missing or wrong. That is for the library's owner, below.

### Setting up pinball, for the library's owner

Nothing is set up on the console. All of it is how each table sits on your
RomM server: one folder for each table, inside your `pinball` folder. The
folder's name is the table's name in RomM. For example:

```
pinball/
  Terminator 2 (Williams 1991)/
    Terminator 2 (Williams 1991).vpx
    pinmame/
      roms/
        t2_l8.zip
```

- **What goes in a table's folder:**

  | In the folder | What it is | When |
  |---|---|---|
  | `<table>.vpx` | The table. Exactly one | Always |
  | `pinmame/roms/<rom>.zip` | The real machine's ROM, left zipped, under the name the table asks for | A table of a real machine |
  | `pinmame/nvram/<rom>.nv` | The machine's memory file. Each person's first game starts from a copy of it. Older packs keep it in `nvram/` | A machine that takes no coin without it |
  | `pinmame/altsound/<rom>/` | A replacement sound pack | A table that has one |
  | `pupvideos/` | A video pack | A table that has one |
  | `<table>.vbs` | A fixed script, named as the `.vpx` is | A table whose own script fails here |
  | `<table>.ini` | The table's own settings, which change how it looks | A table that comes with one |

  It is what a table pack already is, and the layout Batocera uses.
- **Fixed scripts.** Visual Pinball X on Linux cannot run some tables'
  scripts as they come. The
  [vpx-standalone-scripts](https://github.com/jsm174/vpx-standalone-scripts)
  project keeps fixed ones, each for one version of one table.
- **If a table's settings file never reaches the console**, look in RomM's
  `config.yml`: an older RomM setup lists `ini` under `exclude`, `roms`,
  `multi_file`, `parts`, `extensions`, which leaves it out of every game's
  folder. Take it out of that list and scan again.
- **A zip or 7z of the folder plays too.** The folder is the better way:
  you can add or change one file later without packing it again.
- **Scan after you add or change a table.** A console that has already
  played the table fetches it again at its next start, as long as the
  change made the folder's size different.
- ***Couldn't start this game*** means the folder has no `.vpx` or more
  than one, or the machine's ROM is missing, under another name, or one
  that will not run.

### Operator settings (not supported)

With a keyboard plugged into the console, End is the machine's coin door,
and 7, 8, 9 and 0 are the four operator buttons behind it. On most machines
8 and 9 change the volume, and some need the coin door open first. What you
change is kept with your save. These menus are the machine's own and differ
on every table, so CabinetOS gives no support for them. If a table stops
behaving after a change, remove your save for it and it starts fresh.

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
| Switch, PS3, Xbox, Xbox 360, Wii U, PS Vita, Model 2, Model 3, Chihiro, Lindbergh, Windows Arcade and pinball | No | No | No |

Saves sync for every system. See [Saves, states and sync](saves.md).
