# CabinetOS architecture

How the code is laid out, what each part owns and must never do, and what
happens, step by step, in the flows that matter most. Written from the code
at the restructure of #398 ("Audit the code and restructure it for
contributors (main.cpp is 20,000 lines)"), October 2026. Start with
[CONTRIBUTING.md](../CONTRIBUTING.md) if you have not.

**When you change the layout, change this file in the same pull request**:
a new file, a moved job, a renamed part, or a change to who calls whom.

## 1. The map

### The repository

| Folder or file | What is in it | Where it ends up |
|---|---|---|
| `frontend/` | The console's one program, in C++20: `src/` (418 files, one folder; the Makefile compiles these, rcheevos and Sigil), `data/` (shaders, controller lists, `vectrex-overlays.json`, which Vectrex game takes which screen sheet, and `light-gun-games.txt`, which home games take a light gun, made by `tools/light-gun-games.py` with `light-gun-games-checked.txt`, the hand-kept changes to Batocera's list it reads, and `four-player-games.txt`, which Genesis games take four players through which adapter, kept by hand), `third_party/rcheevos/` (RetroAchievements, vendored), `third_party/sigil/` (Sigil, RomM's save library, vendored at the commit RomM builds in, for Switch saves), `covers/` (the stand-in library's covers), `tools/fake-nmcli/` (a stand-in network tool for trying first run) | `/usr/bin/cabinetos-frontend` |
| `frontend/ps2/` | The PlayStation 2 host around PCSX2, compiled by `cores/build-pcsx2.sh` into `cabinetos-ps2.so`, not by the frontend's Makefile (so a pull request to `main` never compiles it) | `/usr/lib/cabinetos/cores/` |
| `wiibridge/` | `cabinetos-wii-bridge`, a stand-in for each real Wii Remote; GPL, its own program | `/usr/libexec/cabinetos-wii-bridge` |
| `linkup/` | `cabinetos-linkup`, LinkUp's own program, so a firewall can tell it from the frontend and off can mean off (#654): `conductor.cpp` (what it does: the frontend's commands, the server's events, one game with a friend), `noise.cpp` (Noise and the slow hash on OpenSSL; `noise-test.cpp` holds it to `noise-vectors.txt` and `proof-vectors.txt`, and `friend_sound.cpp` to a host's clock), `server_link.cpp` and `pairing.cpp` (every request to the LinkUp server), `keys.cpp` (what it keeps, in `/var/lib/cabinetos/linkup`), `box.cpp` (what two consoles seal for each other), `rtc.cpp` (webrtcbin, its ports, the links it gathers on: the cable when one is connected, never a tunnel; and its data channels), `capture.cpp`, `stream_host.cpp`, `stream_friend.cpp`, `friend_sound.cpp` (the friend's sound: a queue of its own, played through PipeWire at the host's pace), `bitrate.cpp`, `portmap.cpp`, `local_socket.cpp`, `hexutil.h` and `jsonutil.h` (hex, base64 and a few words over json-c), and `probe.cpp` (a console on the command line, for `tools/linkup-interop.sh`, not in the image). What it says to a server is `PROTOCOL.md` in MMagTech/cabinet-linkup, whose one tested release is pinned in `ci/linkup-server.txt` | `/usr/libexec/cabinetos-linkup` |
| `cores/` | How every emulator the image carries is built: `build-core.sh` (23 libretro cores, each pinned by commit in its `case` arm, and FinalBurn Neo's list of where each game keeps its high scores), `fetch-mame.sh` (the 24th, MAME 0.289, libretro's own build fetched and checked at its pins, with its plugins and catalogue), `build-pcsx2.sh`, `build-cemu.sh`, `build-sm2emu.sh` (sm2-emu, Sega Model 2's emulator, a program of its own), `build-supermodel.sh` (Supermodel, Sega Model 3's, a program of its own too, with SDL2_net beside it), `build-xemu-chihiro.sh` (xemu-chihiro, Tovarichtch's xemu fork for Sega Chihiro, a program of its own too), `build-windowsarcadeloader.sh` (windowsarcadeloader, Windows Arcade's launcher and its Windows payloads, a program of its own, built by its own `build.sh` in `windowsarcadeloader-builder/`'s two containers, Fedora 45 and, for the one payload it compiles with Mono, Ubuntu 24.04's Mono), `build-sunshine.sh` and their builder containers; `options/<core>.txt`, every option each core declares at its pin; `arcade-sets.sh`, each arcade emulator's catalogue from its own list at its pin (CI), Linux Loader's from its source at the release `build_files/install-linuxloader.sh` pins, and windowsarcadeloader's from its source at the commit `build-windowsarcadeloader.sh` pins, with the files its games' Windows setups install, read from winetricks' source, tracked as `windows-arcade-files.txt`, which `tools/windows-arcade-admin.sh` reads | `/usr/lib/cabinetos/cores/` and the emulators' folders |
| `build_files/` | The image build's scripts: `build.sh` and the scripts it calls (remove the desktop, the storefronts and the help pages, set up the session, the branding), `install-*.sh` (one per piece the image carries; `install-linkup.sh` adds the one package LinkUp needs and fails the build if a GStreamer element it builds from is not there; `install-sinden.sh` adds Mono, which Sinden's light-gun software runs on, and fails the build if Sinden's files are not the ones it pins or a command the software runs is missing; `install-mame.sh` puts MAME 0.289 beside the cores, in a layer of its own; `install-sm2emu.sh` puts sm2-emu in `/usr/lib/cabinetos/sm2emu` and its catalogue beside the cores, `install-supermodel.sh` Supermodel in `/usr/lib/cabinetos/supermodel` and its catalogue the same way, `install-xemu-chihiro.sh` xemu-chihiro in `/usr/lib/cabinetos/xemu-chihiro` and its catalogue the same way, `install-linuxloader.sh` Linux Loader's own AppImage unpacked into `/usr/lib/cabinetos/linuxloader` with the image's libraries taken out and its catalogue beside the cores, and, called from `build.sh` with `packages`, the 32-bit packages it uses and pipewire-alsa's 32-bit half, `install-windowsarcadeloader.sh` windowsarcadeloader in `/usr/lib/cabinetos/windowsarcadeloader` in the loader's own layout, with GE-Proton11-14's Wine tree and winetricks 20260125, each pinned by checksum, in `wine-runners/`, Wine's Windows files labelled `textrel_shlib_t` so Wine can load them from the composefs `/usr` (#772), and its catalogue and files list beside the cores, in a layer of its own, `install-rpcs3.sh` RPCS3 in `/usr/lib/cabinetos/rpcs3` with `rpcs3-config-database.json` beside it as `config_database.dat`: the snapshot of the RPCS3 team's per-game settings, which `tools/fetch-rpcs3-config-database.py` refreshes when the pin moves, with the pin it was taken against in `rpcs3-config-database.pin`), `require-*.sh` (checks that fail the build), `sound-output-rule.sh` (the build fails if a WirePlumber update changes what the sound rule stands on, #655), `sound-backup-output.sh` (pipewire-pulse starts at login, so a backup output catches the sound while the TV's is gone, #228), `wifi-scan-rule.sh` (the build fails if a NetworkManager or wpa_supplicant update changes what the Wi-Fi scan rule replaces or stands on, or the power saving setting is not read, #666), `labels-old-consoles-know.sh` (the Containerfile's last step but the version: any file whose SELinux label is of a type Fedora 44's policy lacks gets the label Fedora 44's own rules give it, from `selinux-fedora44/types` and `selinux-fedora44/file_contexts`, so a console on an updater from before #785 can still put the image in; the build fails if one is left) | run once, inside the image build |
| `system_files/` | Files copied over the image as they are: the session script, systemd units, the root helpers in `usr/libexec/`, polkit rules, udev rules, the diagnostic report, which output plays the sound (`usr/share/wireplumber/`, a WirePlumber script and its setting file), Wi-Fi's background scans and power saving (`usr/lib/NetworkManager/`, a dispatcher script and a setting file), Sinden's light-gun software (`usr/lib/cabinetos/sinden/`, as Sinden ships it but for its camera library, rebuilt for Fedora) and what runs one copy of it for each gun while a light-gun game or the calibration screen wants the gun's aim (`usr/libexec/cabinetos-sinden`, `cabinetos-sinden@.service`, which the console starts and stops, and the polkit rule `70-cabinetos-sinden.rules` that lets it), the rule that keeps a gun's mouse and keyboard for the console alone (`72-cabinetos-light-gun.rules`), and a few files in `etc/` (the SSH settings, the update signing key, `adjtime`: the PC's clock in local time where no installer set it) | `/usr` and `/etc` |
| `ci/` | What the workflows run: collecting the build outputs (`stage-image-payload.sh`), the installer ISO repacked in CabinetOS's look after bootc-image-builder makes it (`brand-installer-iso.sh`, `build-disk.yml`; `tools/installer-vm.sh repack` runs it for test ISOs), the file a tester writes to a USB drive, made from the builder's raw disk and then booted in a VM (`make-portable-image.sh`, `check-portable-boots.sh`, `build-disk.yml`), the downloads put on Cloudflare R2 (`publish-to-r2.sh`, `build-disk.yml`), the key each core's build is cached under (`core-cache-key.sh`, `build-core.yml`), the outside files the image build needs, fetched once and kept in CI's cache (`fetch-pinned.sh`), what each layer of the image holds, failing the build if the build context is in one (`layer-report.sh`), and how much a console holding one image downloads to update to another (`compare-images.sh`), version numbers (`next-version.sh`), promoting the tested image (`promote-tested.sh`), watching the Bazzite base (`check-base-update.sh`, with `base-report.py` writing the pull request's notes and checks), whether each Flathub pin can still be downloaded (`check-flatpak-pins.sh`, `flatpak-pins.yml`), whether Sigil's pin is the commit the RomM the console needs builds in (`check-sigil-follows-romm.sh`, `sigil-pin.yml`), the checks every pull request runs (`checks.yml`: `check-romm-paths.sh`, `check-romm-api.py`, which holds what the RomM client sends and reads, `romm-api-uses.txt`, to RomM's own description of its API, `romm-api.json` (taken again by `fetch-romm-api.sh`), and which `romm-api.yml` runs each month against RomM's newest release, found by `newest-romm.sh` as `check-sigil-follows-romm.sh` finds it, `check-doc-paths.py`, `check-project-index.sh`, `check-long-files.sh`, `check-docs-list.sh`, `check-decisions.sh`, `check-licences.sh`, `check-rpcs3-snapshot.sh`, `check-vendored-copies.sh`, that each library copied into `frontend/third_party` is its own files unchanged, `check-code-and-docs-agree.py`, which holds what a pull request touches to the comments naming what is there, each header's functions being defined and no private address, and reads the whole tree for the skill of the same name, `check-linkup-no-network.sh`, that the frontend's LinkUp files hold no internet, and, inline in `checks.yml`, whether the tracked Windows Arcade files list, `cores/windows-arcade-files.txt`, is the one the pins make), the one LinkUp server release the console is tested against (`linkup-server.txt`, by digest; `build-frontend.yml` runs `tools/linkup-interop.sh` against it), and the frontend's checks and reports (`build-frontend.yml`: `check-new-warnings.sh`, `run-self-tests.sh`, which `memory-check.yml` also runs on a build with AddressSanitizer on each push to `testing`, `list-arcade-changes.sh`, every arcade game whose emulator a catalogue change would move, `report-unused-code.sh`, which calls `warn-unused-touched.sh`) | GitHub Actions |
| `.github/` | The workflows, the issue form for players, and the pull request template | GitHub |
| `tools/` | Test and maintenance tools, run by hand; they take their machines from the environment (CONTRIBUTING.md, "Running and testing"). One also runs in the image build: `fetch-vectrex-overlays.py`, which `build.yml` runs to fetch the Vectrex screen sheets (#224) into the payload. `light-gun-games.py` makes the home light-gun list (`frontend/data/light-gun-games.txt`) from Batocera's list and the dump databases at their pins, run by hand when a pin moves or the hand-kept changes do. One is run by people outside the project: `windows-arcade-admin.sh`, the library owner's script for Windows Arcade, on a Mac, Linux or Windows through WSL, with two jobs, `files` (downloads every Windows file the pinned loader's games need, as `cores/windows-arcade-files.txt` lists them, checks each and packs them into `windows-arcade-files.tar` for RomM's firmware) and `games` (writes a game's `<gameid>.windowsloader` file into its folder, zip or 7z, the game picked from the loader's own list by name). It runs nothing of Windows and changes nothing else in a game; the wiki walks the owner through it | nowhere |
| `disk_config/` | The installer, test-disk and portable-disk layouts (`iso.toml`, `disk.toml`, `portable.toml`), and the installer's look, which `ci/brand-installer-iso.sh` puts on the ISO: its boot menu (`grub.cfg`, with `grub-theme.txt` and `grub-background.png` under UEFI), Anaconda's settings, stylesheet and logo (`installer.conf`, `installer.css`, `installer-logo.png` and its `@2x`), and its title without Fedora's version (`installer-en.po`), and the line with moving dots while it loads (`installer-wait.sh`, `installer-wait.service`). The pictures are drawn by `tools/make-installer-art.py` | the installer ISO |
| `licences/` | The full licence texts the image ships, and `SOURCES`, where each comes from | `/usr/share/licenses/` |
| `docs/` | The decisions (`decisions/`, one small file each) and the old record they replace (`PROJECT.md`, frozen on 2026-10-23), the lessons, the website (`index.html`, `wiki/`, and `assets/` with its styles and the wiki's search, `search.js`; served by GitHub Pages), and `history/`: docs that describe the project as it was, each saying what replaced it | only `docs/LICENCES.md` |
| `Containerfile` | The image: the Bazzite base pinned by digest, then the build scripts in several layers | |
| `Justfile`, `cabinetos.env` | The build recipes CI calls, and their parameters | |
| `base-manifest.txt` | The base image's package list, for the monthly base-update check | |
| `AGENTS.md`, `CLAUDE.md` | What an AI coding tool reads before it changes anything: `AGENTS.md` for any tool, `CLAUDE.md` for Claude Code, which holds the seven rules for every change that both point to | nowhere |
| `.claude/skills/` | One folder per skill, named for the job it does, each a `SKILL.md` of plain Markdown that any AI tool can read as instructions; the first is `check-emulator-update`, `check-code-and-docs-agree` is the full read-only audit of the code against the docs, for before a release or with the monthly base update, and `check-security-fixes` reads every pin of ours that takes in outside data (Sunshine, rcheevos, the emulators) for publicly known security holes, with the monthly base update, which covers what comes from Bazzite | nowhere |

### frontend/src

Each file opens with a comment saying what it holds; read that first.
Where a screen and the App's side of the same feature would share a name,
the screen's file says so: `libraryscreen.cpp`, `searchscreen.cpp` and
`detailscreen.cpp` are screens, and `library.cpp`, `search.cpp` and
`detail.cpp` are the App's side. A `*flow.cpp` file is the App's side of
one feature, most of them reached from Settings. Every App member function
is in the file named for its feature, and
`grep -n 'App::name(' frontend/src/*.cpp` finds it.

| Area | Files |
|---|---|
| Start and the frame | `main.cpp` (main() and App::run, the start-up in order), `cli.cpp` (every flag but `--check-option-tables`, which `main()` answers before the App exists), `startup.cpp` (start-up and shutdown steps), `frame.cpp` (the frame loop; its order is the behaviour), `input.cpp` (every event, in the order that decides who gets it), `nav.cpp`, `bar.cpp` (the top bar), `curtain.cpp` |
| The App | `app.h` (everything the program holds, as one struct), `actions.cpp` (the one place a screen's request is answered) |
| Screens | `screens.h` (what they share), `libraryscreen.cpp`, `grid.cpp` (a grid of games, a platform's, a collection's or the Arcade tile's, and where a press moves its focus, `gridStep`: a fresh Right or Left reads on across the rows, a held one, `App::navigate` told so by `App::repeatHeld`, stops at the row's end, #765), `searchscreen.cpp`, `detailscreen.cpp` (a game's page), `settings.cpp`, `accountpanel.cpp`, `qrlink.cpp`, `choice.cpp`, `pin.cpp`, `keyboard.cpp`, `downloads.cpp`, `manualview.cpp` (a game's manual; its pages are `manual.cpp`, the base image's `pdfinfo` and `pdftoppm` run on a worker), `achlist.cpp`, `startscreen.cpp` |
| App code that draws its own screen | `home.cpp` (Home), `setup.cpp` (first run; its rules are `firstrun.cpp`, with `firstrun_internal.h`), `serverwait.cpp` (the wait for the server at start). These act as well as draw: first run pairs and joins networks, the wait talks to the server |
| Drawing | `ui.h`/`ui.cpp` (the primitives), `design.h` (the design system's numbers), `motion.h`, `text.cpp`, `image.cpp` (covers: what is on the screen loaded first, what a scroll passed taken off the queue unloaded, `ui::Want`), `imagecodec.cpp`, `card.h`, `panels.h`, `screenparts.cpp` (what more than one screen draws: a cover, in the menus' colour while it loads and with the game's name on it when it has none, the press prompt, a tick (Downloads' rows, the light guns' calibration finish), and the focused game's line beside a heading that Home, a grid and Search share, which ends with a greyed game's reason, or with the controller it needs and nobody has on, from `App::controllersOn` in `launch.cpp`: *Needs a controller*, *Needs a Wii Remote*), `look.cpp` (the menus' colour), `looks.cpp` (a system's screen looks, and beside each look that bends the picture the settings that draw it flat), `vectrexsheets.cpp` (a Vectrex game's screen sheet over its picture, the picture fitted inside it, and the pause menu's Overlays choice, #224), `backdrop.cpp`, `notice.cpp` and `noticegallery.h` (the short messages), `qr.cpp` and `qrtexture.h`, `timewords.cpp`, `capture.h` (the SIGUSR1 picture), `shaders.inc` |
| The RomM client | `romm.h` (its face and its rules), `romm_types.h` (what it hands back), `romm_internal.h`, `romm_http.cpp` (every request goes out here, and only to the RomM server, #380; and which tokens are still in use, `romm::tokenHeld`), `romm_pairing.cpp` (reaching and pairing, and a token revoking itself), `romm_library.cpp`, `romm_playdata.cpp`, `romm_snapshots.cpp` (RomM 5.5's save channels: a game's channels listed, a channel's history, a snapshot pushed and RomM's answer read, RomM's content hash of a save or a state, and a game's channels written back in RomM's form for the console's copy of them, #346), `romm_codes.cpp`, `romm_racetest.cpp`, `romm_snapshots_test.cpp` (`--romm-snapshots-test`), `romm_tokens_test.cpp` (`--token-revoke-test`, for `tokenrevoke.cpp` and what the client does for it) |
| Library data | `library.cpp` (the store of cards, the shelves, and the Library's tiles: one per platform, and one, Arcade, for every arcade folder, `teknoparrot`, the Windows arcade games', among them, `tileGroups`; what Home and the Library are made from asked of RomM and built in two halves, `readLibrary` and `putLibrary`, whole at start, at an account switch and back online, and in place while the console is on; the read also learns, once per game, each Lindbergh game's program and each Windows arcade game's id, `lindberghprograms.cpp`; for a game kept as one zip or 7z that RomM listed nothing inside, the answer, none, is held in memory only, so it shows Not supported at once and is asked of RomM again at every read), `libraryrefresh.cpp` (when Home and the Library may ask RomM again, the one read out and its answer put into the live library, and where Home's highlight goes; the same lists built again from what is in hand as the light guns or the Wii Remotes come and go, `controllersNow` and `followControllersOnScreen`, #575, #781; `--library-refresh-test`, #730), `glide.cpp` (how a row of Home, the Library's tiles, Settings' rows, a panel's answers, a grid of games and Search's results get to what a change made of them: what stayed slides, what came or went fades; which is which, `glide::follow`, by each screen's own rule, `rowsFrom` in `settings.cpp` and `answersFrom` in `choice.cpp`), `catalog.cpp` and `catalog_internal.h` (which platforms play, on which core), `arcadematch.cpp` (which emulator plays an arcade game, from its zip's name for a grid and its files at Play, a light-gun game only on an emulator handed a gun while one is plugged in and greyed otherwise (`setGunReady`, which `startup.cpp` sets from `lightgun.h`), the greyed one still naming the emulator that plays it, in its answer and in `catalog.cpp`'s coverage, so its save is fetched for offline (`offline_sync.cpp`), a converted Chihiro image's name and the ID in its boot.id, a Lindbergh game's program and its fingerprint, and that version's own picture size, `lindberghSize`, or a Windows arcade game's `<gameid>.windowsloader` file, by its name among RomM's list of the game's files for a grid and found at the top of its folder or one folder down at Play, against the catalogues `cores/arcade-sets.sh` makes; whether a platform is the Windows arcade games', RomM's own `teknoparrot`, `isWindowsSlug`; what windowsarcadeloader's catalogue gives a Windows game's setup and start, its Windows setup's name, winetricks verbs, picture options and runner, `windowsGame`, and the files `windowsarcadeloader.files` lists, `windowsFiles`; and reading a zip's or 7z's files, a CHD's SHA1 and a Chihiro image's ID), `covercache.cpp` (covers kept on the drive, held under 1 GB as they are written, the least recently used going first), `covertiles.cpp` (the cover a shelf, a grid or Search draws: RomM's large cover shrunk once to the most a tile shows and kept on the drive under a name of its own, `romm::coverOfSize`; and every game's made ahead, one at a time, while no game is on, up to three quarters of the drive's budget, `covertiles::Ahead`), `coverfill.cpp` (the Library's platform covers, and the games' tile covers offered to `covertiles::Ahead`, `App::pumpCoversAhead`), `search.cpp`, `codecache.cpp` and `gametdb.cpp` (game codes and controller lists read off files), `samplelibrary.h` (the stand-in library) |
| A launch and a game in play | `launch.cpp` (the frame thread's half; FinalBurn Neo's list of where each game keeps its high scores linked into the system folder), `launch_routes.cpp` (the worker; a Lindbergh game's, a Windows arcade game's and a pinball table's whole folder share `wholeFolder`, the table's found in it by `pinballFolder`), `play.cpp` (in play, and leaving), `arcadesettings.cpp` (holding Start in an arcade game opens its own settings), `mamehome.cpp` (MAME 0.289's home folder before each of its games: its plugins, the ini that starts its high scores, and this person's scores; and in a light-gun game every player's crosshair off in the game's own settings file, `crosshairsOff`, `--mame-home-test`), `screenview.cpp` (L3 shows a DS or 3DS game's screens both, top or bottom; the DS's lid on R2), `pace.cpp` (the game frame), `pausemenu.cpp`, `gamesession.h`, `romfile.cpp` (what to hand a core), `lindberghprograms.cpp` (what each Lindbergh game and each Windows arcade game in RomM holds, a Lindbergh game's program or a Windows game's `.windowsloader` id, asked of RomM once and kept with the size RomM gave the game, in `config/lindbergh-programs.json` and `config/windows-arcade-games.json`, for the grids and Play), `ncch.cpp` (whether a 3DS file is one Azahar plays: an encrypted dump or a CIA is refused before the core; and whether a name is a CIA's, the games `catalog.cpp` hides from every list), `disc.cpp`, `discs.cpp`, `rewind.cpp`, `states.cpp`, `presswriter.cpp` (what a press of Save state or Screenshot leaves, written off the frame thread), `rumble.cpp` |
| The libretro host | `core.h`, `core.cpp`, `core_state.h`, `core_*.cpp` (discs, hardware rendering, input, memory, options, picture, PS2), `netblock.cpp` (no emulator in the program reaches the network: the program's own `socket`, name lookups and `pthread_create`, exported for every library, refuse an emulator library's; `core.cpp` and `ps2.cpp` tell it what they load), `vkhost.cpp`, `vkhost_state.h`, `vkbridge.cpp`, `libretro.h` and `libretro_vulkan.h` (the libretro API, the RetroArch team's), and the console's three option tables: `coreoptions.cpp` (set on purpose for every game), `quality.cpp` (Picture quality) and `sysopts.cpp` (a system's pause-menu options); `screenfx.cpp` (screen looks: RetroArch's presets run, each handed the game's picture no larger than the space it draws into, with a look's flat settings over them in a light-gun game) |
| PlayStation 2 | `ps2.cpp`, `ps2window.cpp`, `overlaywin.cpp`, and `frontend/ps2/` (its `CabinetPS2Bios.cpp` chooses each game's BIOS by the game's region; its `CabinetPS2Gun.cpp` makes a light gun the GunCon 2 in a USB port; its `CabinetPS2Slots.h` is the one table of which PCSX2 controller slots each player is in, without the multitaps and with one in each port, which `ps2.cpp` includes too) |
| Emulators run as programs | `standalone.h`, `standalone.cpp`, `standalone_internal.h` (what the emulators' own files share), `updates.cpp` (a Switch, PS3 or Xbox 360 game's updates and DLC, #181: which of RomM's files they are, where they go in the game's folder, dropping one the server no longer lists, the log's one line per file at each Play, `updates::say`, and the note of which update each person's saves were made on, `updates::noteSaveUpdate`; called by `launch_routes.cpp` and the three emulators' files), `standalone_play.cpp` (also the pause over the game, for its pause menu or the light guns' calibration screen, `pauseStandalone`, and what the console draws over the game in play: the dim, the pointer for a game touched through the console, the Vita's, and the light gun's border around the whole screen over a light-gun game handed the guns, which cannot shrink the program's picture, unless the program draws its own, `ownGunBorder`; and the guns handed to that game, made with it and gone with it, `endProgramGuns`, #575; for a program that reads no gun, only a stick, each gun's aim laid onto its picture on its player's right stick and its buttons pressed on that player's virtual controller, and for one handed the virtual guns, gun 1's Start, coin and D-pad pressed on player 1's too, by `lightgun::padPresses`, rule 4, and on the PS3 with no pad seated its front right as Cross, for the PS3's own boxes, `standalone::gunPadPresses`, `gunsOnPads`; and the launch curtain held over a pinball table until VPX says it is up, a first start's Reset pressed behind it, `followPinballCurtain`), `standalone_eden.cpp`, `standalone_xemu.cpp`, `standalone_rpcs3.cpp`, `standalone_xenia.cpp`, `standalone_cemu.cpp`, `standalone_vita3k.cpp`, `standalone_sm2emu.cpp` (Sega Model 2: sm2-emu's settings, written whole in the person's folder for the game, with a game's buttons on a fight stick where the stick's rules put them, and in a light-gun game its gun mode on the virtual guns, `sm2emuGunLines`), `standalone_supermodel.cpp` (Sega Model 3: Supermodel's settings, written whole in its home, which is its working folder, with the person's NVRAM folder for the game linked in, and its buttons laid out the same way; in a light-gun game each gun's aim first on its player's right stick, and where it draws the game, `supermodelGunPicture`, for laying the aim there), `standalone_chihiro.cpp` (Sega Chihiro: xemu-chihiro's settings, written whole in the person's folder for the game, which is its data folder, `chihiroSettings`; the board's files taken out of RomM's BIOS zips into its home once for everyone; a player's card found again by its name; its shader caches linked to one folder in its home; in a light-gun game each player's gun the virtual gun it names by its ids, `chihiroGunIdentity`, and its buttons by the fork's pointer numbers, `gunButton`), `standalone_lindbergh.cpp` (Sega Lindbergh: Linux Loader's settings and controls, written whole in the person's folder for the game, the same for every game, and its sandbox's own `/var/tmp` with the game's folder and the person's at fixed paths with no space; a light-gun game's guns on each player's right stick, and where the loader draws a version of its own size, `lindberghGunPicture`), `standalone_windows.cpp` (Windows arcade boards: windowsarcadeloader's root in its home, links to the image's files and a real Windows setup folder, and its settings layer, written whole before every start, the same for every game but for the game's own picture options, set by the level, `windowsLayer`; the game's folder under this person's layer through fuse-overlayfs and the one Windows setup under another through bwrap's overlay, in a process space of its own, so neither is ever written; the game's own registry keys kept and laid back; what of the two layers is the save, `windowsSaveFile`; in a light-gun game its own gun reader on the virtual guns and its own border, `windowsGunInput` and `windowsGunEnv`; and the Windows setup built once from the library owner's file with no network, `windowsSetup`, pass after pass for as long as each puts in a verb the last left out, every pass in `logs/windowsarcadeloader-setup.log`, and `--windows-setup-test`), `standalone_vpx.cpp` (pinball tables, #812: Visual Pinball X's `VPinballX.ini` written whole in its home before every start, and the table's own `<table>.ini` handed to it as `table.ini` there with the console's settings over it, so nothing is written in the table's folder for settings, `prepareVpx`; the same controls on every player's virtual controller, its Guide VPX's Reset; the picture's size by the level, `quality::vpinballLines`; the score corner by the player's Score row in the pause menu (`pausemenu.cpp`), kept in `config/vpinball-score.json`, else on for a table with no machine ROM; what of the table's folder is the save, PinMAME's `pinmame/nvram/` and `pinmame/cfg/` and the script's `user/VPReg.ini`, put in before a start and taken out after it with the note in the game's folder, as for xemu, `vpxBeforeStart` and `vpxAfterEnd`; the machine memory a table's folder came with, copied aside in the folder (`.cabinetos-memory/`) as it is unpacked, `keepTableMemory`, which a person with no machine memory in their save starts from; and whether a start is a table's first for this person on a machine with nothing to start from, no memory in their save and none the folder came with, `pressesResetFirst`), `vpad.cpp` (the virtual controllers: the plain uinput ones, and beside each one for RPCS3 a motion device that carries the player's tilt, #683, and a guitar's seat sent in a PS3 guitar's shape, its tilt on its own motion device (`guitar.h`), and for xemu-chihiro the d-pad moving the left stick too, and for a Windows arcade game whose profile lays out no pad of its own, each pad player's eight buttons turned to where the console's other arcade systems put them, judged per player at each press so a known fight stick is sent as it is, `arcadePadButton`; which kind an emulator gets, whether it is told about guitars, and the d-pad on the stick, are switches on its row, and the Windows arcade game's turn is asked of `standalone.cpp` per game, `turnsArcadePads`), `vdualsense.cpp` (the stand-in DualSense Eden, Cemu and Vita3K are given in place of the plain controller, #669: a `/dev/uhid` device with Sony's id, which the kernel's own PlayStation driver turns into a gamepad, a motion device and a touchpad sharing one uniq, so the emulator's SDL pairs the player's tilt by itself, and for a pad without sensors one whose motion device the emulator cannot open; its report thread, the driver's three questions answered, rumble back, and `--dualsense-test`), `vtouch.cpp` (the virtual touch screen the pointer touches with, and gamescope passing touch through), `vgun.cpp` (the virtual light guns, one per player in a light-gun game of a program that reads guns itself, each written from the gun reader's own thread as the game sees the gun, #575; `--virtual-gun-test`), `standalone_guns_test.cpp` (`--program-gun-test`: what each program's settings say of the guns), `standalone_settings_test.cpp` (`--program-settings-test`: each settings file written for a program holds each table once and each key once in it), `standalone_vpx_test.cpp` (`--pinball-memory-test`: a pinball table's own machine memory starts each new player, and no player's memory reaches another), `xtitles.cpp`, `xboxhdd.cpp`, `x360profile.cpp`, `dolphinprep.cpp` |
| Saves and states | `savetable.cpp` (what each core writes, where, which of its files it writes only as the game closes, which save is an arcade board's own memory that the emulator writes as the board runs (`SaveForm::boardMemory`), whose battery travels with the cartridge's clock or with Saturn's cartridge beside it, and its two tags on RomM: `emulatorTag` for states, `saveTag` for saves; how RomM hands each core another emulator's save, the core's name in Sigil's spelling with the options and profile a request names, `saveForm`, and the check such a save must pass, `SaveCheck`; which files under a folder save's root are the save, `inDirectorySave`, windowsarcadeloader's by `standalone::windowsSaveFile`; which systems have states and rewind, `snapshotsAllowed` and `rewindAllowed`), `saves.cpp` (gathering and restoring all three kinds of save: `syncSave`, `syncDirSave` and `syncFileSaves` each write this console's copy when the save changed and send nothing, a battery that is the same save in another length being no change (`sameBattery`); and, for a start, fetching what RomM holds of the game's save, another emulator's asked of RomM in this console's form and checked, `toOwnForm`, writing the one the start continues from, keeping a save it replaces aside first, and the notes the start leaves), `savepick.cpp` (which save a start continues from, the one rule: RomM's save channels and its saves from before them weighed together, another emulator's in a channel, in none or kept out of one named to be asked for, but never a snapshot whose push named this console's emulator nor the snapshot the console holds, whatever name RomM files its save under (`ownForm`), a save not yet sent winning when the start could not send it first, a save of the console's own that RomM kept beside a channel's current never losing to an older one, and whether the start says "Continuing from another device"; and which of RomM's saves from before channels a start brings into a channel, #346), `savepush.cpp` (leaving a game: what a session left marked as one owed snapshot, where it is aimed, and RomM's answer settled, one push of a game at a time, a state RomM cannot hash left on the console; a start's own push of what it still owes, before it picks, `settleBeforeStart`; a save from before channels brought into a channel by the start that took it, and a save's marker from before them made the game's push; a state marked owed in it as Save state makes it, and the states a game offers and a push names: the three newest under the console's own name, from that push and from wherever they are on RomM; with `--save-push-test` in `savepush_test.cpp`, #346), `savepicture.cpp` (the save's own picture: the game's save looked at once a second, a battery by `sameBattery` while it runs, and a picture of the game taken about a second after it stops changing, or only as the game is left for an arcade board's memory, which changes with nobody saving, the core's frame or, for an emulator run as a program and PlayStation 2 in its own window while it plays, gamescope's, asked from a worker so the main loop that feeds PS2's sound never waits, and cut to the game when the black down both its sides proves to be bars (`cutBars`), kept in the person's pending folder until it goes with that save; with `--save-picture-test` in `savepicture_test.cpp`, #346), `dirsave.cpp` and `filesave.cpp` (their helpers; a folder save's zip in Sigil's unit for Wii, 3DS and Switch, `ZipShape`; a folder whose one file travels as that file, Chihiro's, `aloneInFolder` in `saves.cpp`), `switchsave.cpp` (Switch, the one system converted on the console: a game's title ID read from its dump with the keys Eden is given, and another app's save restored for Eden, through Sigil), `states.cpp` (Save state and Load latest state, and screenshots: what the core is asked for), `presswriter.cpp` (what they leave on the drive, written by workers while the game runs: a state, marked owed as soon as it is there, then its picture; a screenshot, then queued; all of it finished as the game is left, #726), `statefile.cpp` (a state file's layout: the core's bytes alone, or RetroArch's RASTATE blocks with the achievement progress), `savemirror.cpp` (RomM's saves and save channels as last seen, and the snapshot the console holds of each game), `uploader.cpp` (the queue: a game's snapshot, with its save and states, screenshots, time played and favourites), `pending.cpp` (the markers), `offline_sync.cpp`, `playtime.cpp`, `favorites.cpp`; the requests themselves are in `romm_playdata.cpp`, and RomM 5.5's save channels and snapshots in `romm_snapshots.cpp` |
| Storage | `storage.h` (where everything lives, and `pointAt`, a link made or moved), `storage_internal.h`, `locations.cpp`, `cache.cpp`, `drives.cpp`, `drives_fs.cpp`, `udisks.cpp`, `users.cpp`, `accounts.cpp` (each person: name, picture, colour and sound theme), `accountremove.cpp`, `tokenrevoke.cpp` (the tokens the console is done with, revoked on RomM: a re-pairing's old one, a removed person's, and everybody's at Sign out, #545), `fileio.cpp` (every file the console replaces goes through its `writeBytes`: a temporary, fsync, a rename, the folder synced so the name is on the drive too; `syncDrive` waits for one drive, and `keepsSizeWithBytes` says which drives need no care after a power cut, #559), `unsettled.cpp` (the files a launch marked complete that their drive may not have yet, listed on the console's own drive and deleted at that game's next start after a power cut, #559), `prefs.cpp`, `gonegames.cpp` (a game RomM no longer has leaves the drive at a start with the server there, with its record, covers, saves, states and screenshots, #625) |
| Controllers | `multitap.cpp` (four players through the console's own adapter on PS1, PS2, Saturn, SNES, NES and Genesis: one rule, `multitap::decide`, asked by `launch.cpp` as a game starts, on Genesis only for a game on `four-player-games.txt`, which `launch_routes.cpp` asks by the cartridge's fingerprint as the worker finishes (`multitap::listed`, through `lightgun_games.cpp`'s `cartridgeFingerprint`), the list saying EA's 4 Way Play or Sega's Team Player in port 1 or port 2, which gives the core options it adds and the device `core_input.cpp`'s `padDeviceAt` puts in each player's port, and says one `[multitap]` line; on PS1 player 2 is also in the console's second socket, which `core_input.cpp` answers through `copyOf`; on Saturn the adapter is in the second socket, and `core_memory.cpp`'s `Core::loadState` tells every port again after a state, since Beetle Saturn's states carry their devices; with fewer than three players, a guitar, a light-gun game or Remote Play it changes nothing), `players.cpp` (which pad is which player, and whoever presses Play leading the game, player 1 for it, or with every guitar first for a guitar's start, #782, from `LaunchJob::startedByPad`, which `actions.cpp`'s Play, `states.cpp`'s state, `home.cpp`'s Resume and `linkupsession.cpp`'s start of a LinkUp host's game, from the controller that picked it in `linkup.cpp`, set from `input.cpp`'s note of the press, and `discs.cpp`'s Start over on disc N from the player 1 the game had, and `launch.cpp` hands it as the game starts, `players::startedBy`, which `linkup.cpp` also calls with the controller that pressed a LinkUp friend's Join, `frame.cpp` counting the friend's session as a game so the order holds to its end; the Controllers panel, `controllers.cpp`, sets no number; it refuses to seat the console's own stand-in controllers, told by their name, since the stand-in DualSense carries a real pad's id; and which pads were used in the game, marked at a press other than Home by `input.cpp`, and by `standalone_play.cpp` while an emulator of its own has the controllers, and asked by both as a pad goes off: only a pad used in the game pauses it), `tilt.cpp` (a seated pad's motion sensors, its accelerometer and gyroscope, turned on for a player's seat when a game asks and read in SDL's own units; it knows no core or emulator, and `core_input.cpp` answers libretro's sensor interface from it, for mGBA and Azahar, and `vpad.cpp` writes it into each PS3 player's motion device and each Switch, Wii U and Vita player's stand-in DualSense; a LinkUp friend's seat on the host is a pad with the friend's sensors, read the same way (`linkup_pad.cpp`); its test pads serve `--motion-device-test` and `--dualsense-test` too), `fightstick.cpp` (the table of known fight sticks, and an arcade game's buttons laid out on one), `guitar.cpp` (which controllers are guitars, by the XInput subtype in their USB descriptors or the word "guitar" in their USB product string or the kernel's name for them, read once as `players.cpp` opens a pad, which then names it "Guitar"; a guitar's whammy and tilt in the shape PCSX2's guitar takes, which `core_input.cpp` hands a guitar's port, and in a PS3 guitar's shape, which `vpad.cpp` sends a guitar's seat, with RPCS3's two guitars, which `standalone_rpcs3.cpp` writes; `core_ps2.cpp` and `vpad.cpp` read each seat's kind as a game starts; `--guitar-test`), `controls.cpp` (Controls: an arcade game's buttons moved per game, kind of controller and person, kept in `users/<id> - <name>/controls/`; `play.cpp`'s readGameInput reads each pad through it, `launch.cpp`'s startPlaying reads the game's file, and for sm2-emu and Supermodel `standalone_play.cpp`'s startStandalone reads it before `standalone_sm2emu.cpp` and `standalone_supermodel.cpp` write each player's buttons from it into the program's settings), `controlsflow.cpp` (its panel over the pause menu, and the press it listens for, which `controllers.cpp` hands it before anything else sees it), `controllers.cpp`, `bluetooth.cpp`, `btagent.h`, `battery.cpp`, `batteryrow.cpp`, `shortcuts.cpp`, `wiiremote.cpp` (starts the Wii bridge), `lightgun.cpp` (Sinden light guns, #575: found by their USB product string, each gun's mouse and keyboard paired by the USB device they hang from and grabbed from gamescope, read on a thread of its own, from the folder `CABINETOS_LIGHT_GUNS` names instead of `/sys` and `/dev` when it is set; gun 1 and gun 2 by the controllers' rule, `players.cpp`'s Seats with two seats, each gun known by its USB port and a gun back within three seconds never away, and so still there to play with for those three seconds (`lightgun::playable`), and swapped in Settings, Controllers, Light guns, where `gunpanel.cpp` lists each as Light gun (`lightgun::swap`); each in the top bar as G1 or G2, beside the pads' P1, `batteryrow.cpp`'s, while in its seat (`lightgun::seated`, `seatPort`); in the menus their buttons pushed as SDL gamepad presses from a pad id no real pad has, as the Wii Remote's are, and in a game read by state: `play.cpp`'s readGameInput lays each gun's aim onto the picture `drawGamePicture` last drew and hands it to `core_input.cpp` (`Core::setGun`), which answers a core's `RETRO_DEVICE_LIGHTGUN` and tells PCSX2's GunCon 2 its aim (`ps2::setGun`); `launch.cpp` hands every game's core its gun rules, `lightgun::takes` (`Core::setGuns`): a light-gun game the lists name gets the device the console puts in, in each port with a gun, and the options `lightgun::coreOptions` names, which only a gun game gets, once the arcade pick has looked inside it (`Core::addOptionOverrides`): FinalBurn Neo; MAME 2003-Plus and MAME 0.289, whose guns are options and whose gun ports keep the pad, MAME 0.289 taking a gun's Start and coin as that pad's, `lightgun::startAndCoinOnPad`, and its crosshair off in the game's settings file, `mamehome::crosshairsOff`; Genesis Plus GX on a Master System, in a game the home list names (`lightgun::homeGame`, which `launch_routes.cpp` asks of the game's file as the worker finishes); PCSX2, its GunCon 2 in the gun's USB port (`ps2.h`), in a game the home list or PCSX2's own GunCon 2 table names (`ps2::gunGame`); PCSX ReARMed's GunCon or Konami gun in each player's port, and Snes9x's Super Scope, M.A.C.S. rifle or two Justifiers in ports 2 and 3 beside player 1's pad, as the home list's gun word says (`HomeGame::gunGame`, `lightgun::Kind`), a Super Scope game's buttons reversed where it says so (`lightgun::coreOptions`); Beetle Saturn's Virtua Gun, its whole picture shown, and Flycast's light gun, for the Dreamcast, Naomi and Atomiswave, in each player's port; whoever started a home game deciding whether its guns are in (`lightgun::gunsWaitForTrigger`, from `LaunchJob::startedByGun`, which `actions.cpp`'s Play sets from `input.cpp`'s note of a gun's press): one a gun did not start loads with no gun in, and each gun comes in on its first trigger pull in the game (`Core::gunWaits`, `Core::letGunIn`, taken by `play.cpp`'s `followGunsInGame`), but for Opera's 3DO gun, in from the start before or after the controllers as whoever started the game decides (`lightgun::portsFor`); a gun whose port is the pad beside gun 1, the Master System's gun 2, comes in the same way on its own trigger however the game started, the pad there until then; and a core that puts its own gun in has its ports left to it (FCEUmm in every game; Genesis Plus GX on a Genesis or Sega CD in a game a gun started), `core_input.cpp` then answering each gun on a port the core reads a gun from and pressing the pad beside gun 1 with gun 1's buttons (`lightgun::padPresses`, rule 4; what each core is answered, `Core::gunAnswersTest`), and sending the rumble and sensors a core asks of a port to the controller in it and none from a gun's (`playerAt`); in a light-gun game each port is told again what it holds after a state loads (`Core::loadState`), since Beetle Saturn's states carry their devices; `play.cpp`'s followGunsInGame opens the pause menu on the rear right button held a second, counts a press for the dim, plugs a gun that came mid-game, and keeps the border up, which `drawGamePicture` draws around the screen with the picture inside it, and over an emulator of its own `standalone_play.cpp`'s drawOverGame on the console's window, the border and the cameras both by one test, `gunGameHasScreen`: a light-gun game has the screen, a core's or an emulator of its own's; `players.cpp` never seats a gun; `startup.cpp` starts it and tells `arcadematch.cpp` an arcade gun game plays while a gun its emulator is handed is there to play with, plugged in and nobody streaming, a core's or an emulator of its own's (`lightgun::readyFor`, `standalone::takesGuns`, which the game's page follows); for an emulator of its own, each gun as the game sees it told to a follower on the reader's own thread (`setFollower`), which `vgun.cpp` writes into that player's virtual gun, and no gun while a menu has the guns; it also keeps each gun's sight, when its reading was on the screen and when at its edge, its shots, the D-pad held left three seconds and the aim held at the middle while Sinden's software calibrates, and the Recoil switch, which Sinden's launcher reads; a gun not aimed while Sinden's software does not stream from its camera, as `gunaim.cpp` tells it (`setAimed`), reading at the screen's edge with nothing it reports counted; `--light-gun-test`), `guncamera.cpp` (each gun's camera kept at an exposure it sees the border at, #575 rule 12: a sweep of eleven exposures taking the middle of those that saw it, started by the calibration screen or, in a game, by the border flickering or shots with it unseen; the camera found on the gun's own hub and set again whenever it is not at the exposure kept, as after Sinden's software starts again; remembered per gun and per TV in `config/lightgun-cameras.json`; whether the camera streams, from its USB streaming interface's alternate setting (`streams`); on a thread of its own, touching a camera only while `play.cpp`'s followGunsInGame says a light-gun game shows its border and is played, a game of ours or an emulator of its own's, or the calibration screen is open; `--gun-camera-test`), `gunaim.cpp` (Sinden's software run only while a gun's aim is wanted or its settings load, #575: each numbered gun's `cabinetos-sinden@<port>.service` started over D-Bus (`unit.h`) as `play.cpp`'s followGunsInGame says a light-gun game has the screen (`gunGameHasScreen`), a core's or an emulator of its own's handed the guns, paused or not, or the calibration screen is open, and as `launch.cpp` loads a light-gun game or `standalone_play.cpp` starts one, and stopped after; and whenever what the console wants loaded into a gun changes, the gun coming (at the console's start, plugged in, or back after a drop, told by its USB device number) or the Recoil switch (`lightgun::setRecoil`, which calls `gunaim::settingsChanged`), the gun's copy started, or a running one stopped and started again once it has gone, until its camera streams or for 30 s, then stopped unless the aim is wanted; copies a console before it left running stopped at its start; each gun told aimed or not by `guncamera.cpp`'s `streams`, never while no aim is wanted; on a thread of its own, looking four times a second; its rule run with made-up guns by `--light-gun-test`), `guncalibration.cpp` (the light guns' calibration screen, #575 rule 13: a crosshair for each gun where it points, then two steps in order, step 1 each gun's camera swept once it is aimed at the screen, shoots at one it cannot see or has not seen it for three seconds (`guncamera::stepOne`), step 2 the aim, the D-pad's hold counted on the target and Sinden's calibration followed by `lightgun::parked`, a check to finish and the pause menu's fade out; opened by the Light guns panel's Calibrate row and by a gun's D-pad held left over a light-gun game (`gunGameHasScreen`), never in the menus, a hold anywhere else dropped but on the open screen (`lightgun::calibrateHere`): a game of ours, which `pace.cpp` pauses under it, or an emulator of its own, which `standalone_play.cpp` pauses as for its pause menu (`openStandaloneCalibration`); `input.cpp` hands it every press first), `gunpanel.cpp` (the Light guns panel, opened by Settings, Controllers' Light guns row while a gun is in its seat, a drop's three seconds included, as Wii Remotes opens its own: each gun with its player and the swap, Recoil and Calibrate, kept in step with the guns in their seats, a drop's three seconds changing nothing, `lightgun::seated`), `wiipair.cpp`, `wiipanel.cpp`, `wiimii.cpp`, `wii.cpp`, `wiiu.cpp` |
| The machine | `net.cpp`, `wifi.cpp`, `power.cpp`, `power_menu.cpp`, `powerprofile.cpp`, `volume.cpp`, `sound.cpp` (the interface's sounds, generated at start: the clicks and the sound themes, a tune per screen that `frame.cpp` names with `sound::setTune`, the theme each person's from `accounts.cpp`), `gpu.cpp`, `cpus.cpp`, `idle.cpp`, `proc.cpp` (running a program with no shell, and the processes under one in `/proc`, `findDescendant` and `descendants`), `unit.cpp` (asking systemd for a root job), `timezone.cpp` (the time zone first run asks on a console with none: its regions and cities from the tz database, and setting one through `cabinetos-timezone@.service`), `update.cpp` (System update, the console's side), `files.cpp` (File access, the console's side), `server.cpp` and `serveraddress.cpp` (the RomM server this console belongs to) |
| RetroAchievements | `achievements.cpp` (the sign-in and rcheevos' client; its console table names every system), `achievements_ui.cpp`, `ra_list.cpp`, `ra_net.cpp`, `ra_state.h` |
| Settings features | `settingsflow.cpp` (the rows and their dispatch), `settingsids.h`, `about.cpp`, `credits.h`, `access.cpp` (File access and Developer access), `wikiqrview.cpp` and `wikiqr.h` (the Wiki's and What's new's QR codes, made by `tools/make-wiki-qr.py`; How to and the link screen draw them), and one `*flow.cpp` per feature: `accountsflow.cpp`, `downloadsflow.cpp`, `drivesflow.cpp`, `pinflow.cpp`, `serveraddressflow.cpp`, `remoteplayflow.cpp`, `tailscaleflow.cpp`, `steamflow.cpp`, `updateflow.cpp`, `reportflow.cpp`, `gameeventsflow.cpp`; `choiceflow.cpp` asks a question over any screen |
| LinkUp (#654) | `linkupscreen.cpp` (its top-bar screen, and what a console shows in a session with no game to show), `linkup.cpp` (the App's side: the top bar, inviting, answering an invite, the next game, the panels over a game), `linkupflow.cpp` (the Settings rows), `linkupsession.cpp` (the live side: the program's answers, a session with a friend, the friend's seat and picture, `--linkup-script`), `linkup_link.cpp` (the local socket to the program, the only way the frontend reaches it), `linkup_wire.h` (what the two programs say, which both include), `linkup_pad.cpp` (the friend's controller at both ends: what the friend's console sends, its presses, sticks and tilt, and the host's seat for it, a virtual pad with the motion sensors the friend's controller has; what counts as a press for the idle rule; `--linkup-pad-test`), `linkuprules.cpp` (the rules and words, with no SDL), `linkupgallery.cpp` (`--linkup-gallery`: every screen with made-up friends). All the network is `linkup/` |
| Game events (#716) | `gameevents.h` (its face and its rules), `gameevents.cpp` (the messages, the knock on each network, and the one thread that sends them in order), `gameevents_wire.cpp` (one message on the wire: the name looked up, every address it gives held to the home rule, the POST pinned to those addresses, no redirect, no proxy), `gameevents_internal.h` (what those two and the test share), `gameevents_test.cpp` (`--game-events-test`), and `gameeventsflow.cpp` (the Settings row and the App's side of each message). Who calls it: `launch.cpp` and `standalone_play.cpp` beside `playClock.begin` (started), `play.cpp` and `standalone_play.cpp` beside `playtime::close` (ended, which Sleep, Restart and Power off reach too), `frame.cpp` once a frame (the pause menu over a game) and for Done's check, `achievements_ui.cpp` as each pop-up is taken, `linkupsession.cpp` on a LinkUp friend's console (the host's `starting` and `quit`, and the session's end), `power_menu.cpp` (Sleep waits for what is waiting), `startup.cpp` (the exit) and `main.cpp` (the start) |
| Remote Play, Tailscale, Steam, the report | `remoteplay.cpp`, `sunshinelog.cpp`, `tailscale.cpp` (the `tailscale` command, and the rule for when tailscaled runs, which `cabinetos-saved-services` follows at boot), `steam.cpp`, `report.cpp`, `samenames.cpp` |
| Test instruments | `probes.cpp` (runs the probes and calls most self-tests; `--same-names-test`, `--linkup-test`, `--linkup-pad-test`, `--arcade-tile-test`, `--library-refresh-test`, `--rows-glide-test`, `--grid-moves-test`, `--fightstick-test`, `--guitar-test`, `--light-gun-test`, `--ps2-widescreen-test`, `--ps2-multitap-test`, `--mame-home-test`, `--program-gun-test`, `--program-settings-test`, `--pinball-memory-test`, `--virtual-gun-test`, `--gun-camera-test`, `--tilt-test`, `--multitap-test`, `--motion-device-test`, `--dualsense-test`, `--arcade-pad-test`, `--windows-setup-test`, `--arcade-settings-test`, `--arcade-match-test`, `--arcade-changes`, `--screen-view-test`, `--screen-look-test`, `--look-input-test`, `--controls-test`, `--netblock-test`, `--idle-test`, `--keyboard-test`, `--gone-games-test`, `--save-notes-test`, `--save-pick-test`, `--save-push-test`, `--save-picture-test`, `--press-writer-test`, `--game-events-test`, `--romm-race-test`, `--romm-snapshots-test` and `--token-revoke-test` run from `cli.cpp`), `selftests.cpp`, `coretests.cpp`, `testhooks.cpp`, `discrig.cpp`, `optcheck.cpp` (the option-table check CI runs). Most self-tests live in their feature's own file (`players::test` in `players.cpp`, `tilt::test` in `tilt.cpp`, `multitap::test` in `multitap.cpp`, `vpad::motionTest` and `vpad::arcadePadTest` in `vpad.cpp`, `guitar::test` in `guitar.cpp`, `lightgun::test` in `lightgun.cpp` with `gunaim::test` in `gunaim.cpp` and `Core::gunAnswersTest` in `core_input.cpp`, `mamehome::test` in `mamehome.cpp`, `ps2::widescreenTest` and `ps2::multitapTest` in `ps2.cpp`, `vgun::test` in `vgun.cpp`, `standalone::gunTest` in `standalone_guns_test.cpp`, `standalone::settingsTest` in `standalone_settings_test.cpp`, `guncamera::test` in `guncamera.cpp`, `vdualsense::test` in `vdualsense.cpp`, `linkuppad::test` in `linkup_pad.cpp`, `gameevents::test` in `gameevents_test.cpp`, `libraryrefresh::test` in `libraryrefresh.cpp`, `screens::rowsGlideTest` in `settings.cpp`, `screens::gridMovesTest` in `grid.cpp`, `screenfx::test` in `screenfx.cpp`, `screenfx::looksTest` in `looks.cpp`, `romm::snapshotsTest` in `romm_snapshots_test.cpp`, `tokenrevoke::test` in `romm_tokens_test.cpp`, `savepick::test` in `savepick.cpp`, the table `--save-pick-test` runs before `selftests.cpp`'s restores, `savepush::test` in `savepush_test.cpp`, `savepicture::test` in `savepicture_test.cpp`, `presswriter::test` in `presswriter_test.cpp`, `ps3InstallTest` in `standalone_rpcs3_test.cpp`, `standalone::windowsSetupTest` in `standalone_windows.cpp`, and so on). They ship in the program and run only from a flag |

### Where it starts

1. systemd starts `cabinetos-session.service` on the first virtual console,
   as the console's own user (`system_files/usr/lib/systemd/system/`).
2. `cabinetos-session` (`system_files/usr/bin/`) reads
   `/etc/cabinetos/session.env`, then starts gamescope on the screen with the
   frontend inside it. When the machine has no Vulkan device gamescope
   accepts, it falls back to cage (software rendered), and last to a headless
   gamescope so the session stays alive.
3. The frontend's `main()` (`frontend/src/main.cpp`) builds the App and calls
   `App::run`.

## 2. What each part owns, and must never do

- **A screen draws, owns its own focus and scroll, and returns an Action.**
  It never touches the network, the disk or a core. (This is the rule for
  the screens past Home in screens.h; Home, first run and the server wait
  are App code, section 1.) `App::apply`
  (`actions.cpp`) is the one place a request is answered, so a screen cannot
  start a download by accident and can be drawn in a test (screens.h's
  header).
- **The App** (`app.h`) owns everything a screen may not: the RomM client,
  the core, the workers, the cache, the navigation. Its member order is its
  destruction order, members point at other members, and threads hold
  `this`, so it is never copied or moved, and a new member goes where its
  dependencies allow (app.h's header).
- **The frame thread must never wait on the network** (romm.h: "IT MUST
  NEVER BLOCK THE FRAME LOOP"). Downloads, uploads, cover loads and most RomM
  requests run on workers; the frame loop reads their state once a frame
  (`job.h`, `launch.h`). **Not yet true everywhere:** a launch loads the core
  on the frame thread at the press (10 to 80 ms measured, #481, "The picture
  freezes while the console waits on the network or a helper"); the game's
  saves are fetched by the launch worker and only written behind the curtain
  (section 6).
- **While a game runs, the frame thread makes no PNG and writes nothing a
  press asked for** (#726, `presswriter.h`): it is what feeds the game's sound,
  of which a frame or two is waiting. A press keeps it only for the core's own
  state and the frame's read.
- **The RomM client is the only code that talks to RomM.** It is synchronous
  and owns no thread; callers run it on workers. No password ever reaches it
  (RomM's device pairing gives it a token). Plain HTTP must work. It is
  called from many threads at once: the address and the token are read and
  written only under its lock, and a request takes both together (romm.h's
  header). A token the console is done with revokes itself, once no client
  has it and no request is on its way with it (`tokenrevoke.h`,
  `romm::tokenHeld`): after that RomM answers it 401, and a 401 is how the
  console tells another server from its own. Known exceptions are listed
  under "Known gaps".
- **LinkUp's program owns everything on LinkUp's network, and the frontend none of it.** The frontend's
  LinkUp files hold no internet call (`ci/check-linkup-no-network.sh`), and reach `linkup/` over one
  local socket, polled once a frame. The program never draws a menu and never decides a word on the
  screen; the frontend never holds a key. **Off means off:** the program is not running, nothing listens
  and nothing is contacted, and the firewall lock (`cabinetos-linkup-firewall`, loaded at every boot
  before the network) drops everything from its group and everything to its ports whether or not it is
  running. The program asks the lock before anything else, a name lookup included, and exits if it is
  closed. It is walled off from the home folder and the rest of the console's data by its unit.
- **The libretro host** (`core.h`, `core*.cpp`) runs one core at a time
  (`Core::shared()`); libretro's callbacks are plain C, so its state is
  process-wide on purpose (`core_state.h`).
- **Emulators run as programs** are started, watched by their window titles
  and stopped by `standalone*.cpp`; a game in one of them is a game like any
  other to the rest of the console. windowsarcadeloader's runs in a process
  space of its own (`ownPidSpace`), since Wine's server and services belong
  to no process group of the game's: a pause and a stop reach every process
  in it, and nothing of Wine's outlives it.
- **No emulator reaches the network** (#557,
  `docs/decisions/2026-10-26-emulators-get-no-network.md`). Inside the
  program, `netblock.cpp` refuses an internet socket or a name lookup that an
  emulator library's code asks for, its threads included, and leaves the
  console's own requests alone; a library is an emulator's because
  `Core::load` or `ps2::load` loaded it. An emulator run as a program is
  started with no network by the three `proc::spawn` calls that start one
  (`standalone.cpp`, `standalone_xemu.cpp`): bwrap for the image's
  (`noNetwork`), `flatpak run --unshare=network` for the Flatpaks;
  windowsarcadeloader's bwrap adds a process space of its own. A PS3 or
  Vita install and a Windows arcade game's Windows setup, the times an
  emulator runs to do anything but play, go under the same bwrap
  (`noNetworkInstall`; `rpcs3Headless`, `vitaHeadless`, and
  `standalone_windows.cpp`'s `setupSandbox`, with a process space of its
  own), so the setup is built from the library owner's file alone.
  A new core or emulator program is covered by going through those, with
  nothing of its own.
- **No emulator run as a program leaves a core file**
  (`docs/decisions/2026-11-22-no-core-file-for-emulators.md`): `proc::spawn`
  sets its core-file limit to 0 for it and everything it starts, so a crash
  as it closes ends it at once rather than holding the console while the
  system copies its memory. The console's own program, and the cores inside
  it, keep theirs.
- **A Sinden light gun is aimed by Sinden's software and read by the console**
  (#575). Each gun gets its own copy of Sinden's software, in a world
  holding only that gun and its camera (`cabinetos-sinden`, run as its own
  user, `sysusers.d/cabinetos-sinden.conf`,
  `docs/decisions/2026-11-27-one-sinden-copy-per-gun.md`), run only while a
  light-gun game plays or the calibration screen is open, and whenever what
  the console wants loaded into a gun changes (the gun coming, the Recoil
  switch) until its camera streams, since the gun keeps what a copy last
  loaded into it, its buttons and its recoil among them, and a gun that has
  lost power has none of it: the console starts and stops each copy's unit
  (`gunaim.cpp`,
  `docs/decisions/2026-11-28-sinden-runs-only-while-aimed.md`), and takes a
  gun as not aimed until its camera streams. The copy watches the
  camera and sets the gun's aim over its serial port, and since it sees one
  gun, every gun is its gun 1 and sends gun 1's keys. The console never opens
  a gun's serial port, and the two never talk to each other. The console
  reads each gun's mouse and keyboard itself, grabbed from gamescope, and
  tells two guns apart by their USB port, never by their keys or the order
  Sinden's software found them (`lightgun.cpp`). The aim is laid on the flat
  rectangle the picture is drawn in, so while the border is up a screen look
  that bends the picture is drawn flat (`looks.cpp`). The camera's exposure,
  which Sinden's software sets only as it starts, is the console's: it sets
  it while a light-gun game shows its border and is played, a game the
  console draws or one in an emulator of its own, and on the calibration
  screen, and at no other time
  (`guncamera.cpp`). The Light guns panel's Recoil switch reaches Sinden's
  software through the launcher, which reads
  it from the console's `settings.json` as each copy starts; the console
  runs each gun's copy again when it changes (`gunaim.cpp`).
- **Storage** (`storage.h`) decides where everything lives. Eviction only ever
  walks `cache/`; kept games (`roms/`) and save data are never evicted. The
  cache is cleared only by a room check, the same one before every step
  that writes a game (`cache::makeRoom`): what the step will peak at, and on
  top the room the drive keeps for itself (`cache::keptFree`, #766): the save
  floor on every drive (an Xbox game writes its saves into the drive image in
  its own folder, and a pinball table into its folder), and the system reserve on the console's own drive only, so
  saves, states and the system update keep their room; it says "Not enough space" only when the step itself does not
  fit. A system update's download clears the cache down to that room first
  (`updateflow.cpp`, `startUpdate`). The
  one other removal is a game RomM no longer has, kept or played, at a start
  with the server there, with its saves, states and screenshots, once the
  upload queue has tried what that start owed (`gonegames.h`).
  A save, a state or a screenshot owed to RomM is a marker on disk before
  the upload is tried (`pending.h`), so a crash or a power cut cannot lose
  it; time played and favourites are owed in their own files
  (`playtime.json`, `favorites-owed.json`).
- **The frontend never runs anything as root.** It runs as the console's
  user. For a root job it starts one named systemd unit (`unit.h`) whose
  script in `system_files/usr/libexec/` answers in a status file; otherwise
  it asks a system service (NetworkManager, udisks) directly. Either way a
  polkit rule in `system_files/usr/share/polkit-1/rules.d/` names what the
  console's user may do, and anything else is refused.
- **Tailscale is its own switch, in Network**
  (`docs/decisions/2026-11-15-tailscale-own-switch.md`). Only two things
  start or stop `tailscaled.service`: `cabinetos-saved-services` starts it
  at boot, and `tailscaleflow.cpp` starts and stops it from its row, its
  sign-in and the app's start. Remote Play and LinkUp never touch it, so a
  console that reaches its RomM server at a Tailscale address keeps it
  whatever Remote Play is. Both read the same rule, `tailscale::runs`.
- **Game events sends to one address and nowhere else**
  (`docs/decisions/2026-11-15-game-events.md`): the one the owner typed, and
  only when every address its name gives is private, local or Tailscale,
  checked at every send, on a network that answered the knock
  (`gameevents_wire.cpp`, `gameevents.cpp`). It never listens. Off means its
  thread is never started and every call returns at once. It sends nothing
  about one console's setup over LinkUp, and nothing on disk waits to go.
- **Running another program goes through `proc.h`, never a shell.**
  Exceptions today: the `--first-run-writes` and `--playtime-test` self-tests
  remove their scratch folders with `std::system`; the Wii bridge is started
  with `fork` and `execl` (`wiiremote.cpp`); and the frontend restarts itself
  with `execv("/proc/self/exe")` (`startup.cpp`, `serverwait.cpp`).
- **The image** (`Containerfile`, `build_files/`) puts what it installs in
  `/usr`, which every update replaces, and a few settings files in `/etc`
  (`system_files/etc/`, and the signing policy written by
  `require-signed-updates.sh`). Nothing goes in `/var`, which an update never
  touches (lessons rule 9). The `require-*.sh` scripts fail the build rather
  than ship an image that cannot work.
- **CI** builds, stages and promotes. The scheduled jobs (the base check
  and Steam's spare, both monthly on the 1st) open pull requests and never
  merge them; the Flathub pins' check, the same day, opens nothing and fails
  while a pin is near the end of what Flathub keeps. The controller list's
  update runs only by hand, for a pad a player reported, and also only opens
  a pull request.

## 3. The main flows, step by step

### Start-up, to Home

`App::run` (`main.cpp`) calls, in this order:

1. `parseCommandLine` (`cli.cpp`). A flag that exits ends the parse there.
2. `resolveCoresAndServer` (`cli.cpp`): where the cores are (`--core-dir`,
   else `cores/build` or `../cores/build` when it exists from the working
   folder, else `/usr/lib/cabinetos/cores`), and the server's address:
   `--romm`, else `CABINETOS_ROMM`, else `/etc/cabinetos/session.env`, else the console's
   `config/server.json` (`serveraddress.cpp`).
3. `earlyProbe` (`probes.cpp`): the tests and probes that need no storage
   and no window run and exit here.
4. `startStorage`, then `storageProbe`: the storage tree, then the probes
   that need it.
5. `startDisplay`: the window and the GL context.
6. `runFirstRun`: first run, if the console is not set up (`firstrun.h` for
   its rules, `setup.cpp` for its screens). On a console with no time zone
   (one running from a USB drive) it opens at the time zone, before the
   network. After a Sign out it first clears what was that server's
   (`server::finishSignOut`), which begins with every account's token revoked
   on RomM, one try each and three seconds at most (`tokenrevoke::signOut`).
7. `startStartupScreen`, then `connectToServer`: the console waits for its
   server; when there is a game on the drive to play, it goes offline after
   15 seconds and tries the server in the background, otherwise it keeps
   waiting (`serverwait.cpp`).
8. `startBrowsing`; `startSync`, which starts the upload queue and sends
   first whatever an earlier run still owed (`uploader.resendOwed`), and
   with the server there starts the backfill (`offline_sync.h`): the games
   RomM no longer has asked about and removed first (`gonegames.h`), then
   what offline needs fetched; its reconnect thread also sends any revoke of
   a token the console still owes RomM, now and every few seconds after
   (`tokenrevoke::sendOwed`);
   `recoverPowerCutSaves`, which finishes the saves a crash or a power cut
   left in an emulator run as a program (an Xbox game's drive or a pinball
   table's folder, by the note in it, through `recoverDriveSaves`, which
   that game's launch also runs) or in a core
   whose save is files (`finishInterruptedPlay`, which that game's launch
   also runs); then the rest of the start-up steps.
9. `runFrameLoop` (`frame.cpp`) until the console exits or restarts; then the
   game is left, the emulators closed, the core unloaded, and `shutDown`
   (`startup.cpp`): the uploads are sent and RetroAchievements' unlocks put
   on disk first, then the workers are stopped. That rest is given two
   seconds (#305), except for a restart in place; past them the process ends
   and names what it was waiting on.

### Home and the Library keeping up with RomM

What changes in RomM shows with no restart (#730,
`docs/decisions/2026-11-23-library-keeps-up-with-romm.md`). On the frame
thread, once a frame (`App::followLibrary`, `libraryrefresh.cpp`):

1. `libraryrefresh::When` says whether this frame asks for a read: Home or the
   Library came into view, somebody pressed on one of them, or RomM answered
   again after being away, with one of the two up. A minute must
   have gone since the last one ended, by a clock that counts the time asleep
   (`power::upSeconds`); one that never reached RomM is not counted. A start,
   an account switch and the server coming back, which load everything
   (`loadLibrary`), start the minute over (`App::libraryLoaded`).
2. `App::startLibraryRead` hands the ask (`askAgain`: what is already in hand,
   and the newest time RomM gave) to a worker (`job.h`) with a client of its
   own, the live one's sign-in as it is now (`romm::Client::copySignIn`,
   `stopWhen`). The worker only asks (`readLibrary`): the platforms, the two
   lists of collections, the last 16 played, and the favourites RomM changed
   since; more only for a new favourite's entry, a system that hides some
   games whose count moved, and a game played here that RomM does not list.
3. A game, an account switch, a sign-out, a new server address and the console
   going off drop it at once and wait for nothing (`App::dropLibraryRead`); it
   ends within a second by itself, and an answer read for somebody else is
   thrown away.
4. Its answer waits until nothing is in front of the library
   (`App::libraryMayChange`: no launch, panel, PIN, question, Downloads or
   menu, no LinkUp pick or session), a minute at most, and is then put into the
   live library (`putLibrary`): the cards are only added to, a part that did
   not come keeps what was there, a game left here goes by the later of RomM's
   time and the console's (`PlayedHere`), and a heart pressed meanwhile wins.
   `App::keepHomePlace` and `LibraryScreen::refresh` keep the highlight, and a
   changed cover keeps its old picture until the new one is in
   (`Card::coverWas`, `screens::drawCover`). A row or the tiles on screen glide
   to their new places (`glide::Glide`, `App::glideRow`); the covers of games
   new to Home are waited for first, a second and a half at most
   (`App::newCoversIn`). The log says only what changed.
5. The same lists follow the controllers, with no read (#575 rule 8, #781,
   `App::followControllersOnScreen`): as `App::controllersNow` changes, a gun
   coming, the last going for longer than a drop's three seconds, a Wii
   Remote paired, turned on or going off (`wiiremote::anyOn`), or a stream
   starting or ending, and once nothing is in front of the library (step 4),
   Home's rows are taken again from what was read (`showPlayable`, from
   `Library::recentAll` and `favoritesAll`, which keep the games greyed here
   in their places), the grid open or under a game's page is put in its order
   again (`gridOrder`, `GridScreen::reorder`) and Search's results are shown
   again from its last answer (`App::searchShown`, `searchOrder`, which keeps
   the games a grid shows greyed, #758, `SearchScreen::replaceResults`); `App::keepHomePlace`, and the grid and
   Search themselves, keep focus on the game it was on. A game's page follows
   by itself (`App::followControllersOnDetail`).

### Pressing Play on a game

1. The game's page returns an Action; `App::apply` (`actions.cpp`) asks
   `refuseStartWithoutController` (`launch.cpp`), which stops a Wii Remote's
   press on a game that isn't a Wii game, and any press on a Wii game that
   needs a Remote while none is on, then calls `launchById`, which calls
   `beginLaunch` (`launch.cpp`). On the frame
   thread and with no curtain, `beginLaunch` sets the core's options and
   loads the core (not for an emulator run as a program), refuses a
   Download the console cannot keep ("Needs 3.2 GB more space",
   `cache::mayKeep`, against the same room the drive keeps for itself, so a
   games drive needs no system reserve) and records its keep, decides where the game goes
   (`cache::keepLocation`), both by what the game takes at its peak, its
   download and what that unpacks to (`keptBytes`, #769, by the members of
   its archive the game's page read from RomM, `Facts::unpacked`), and
   starts the launch worker.
2. The worker (`launch_routes.cpp`) fetches the platform's firmware from RomM
   first, after asking room for the files not yet in `bios/` at RomM's size
   (`cache::roomForMissing`; "Not enough space" when there is none), then
   takes one of six routes, in this order: a game on several
   discs, a game installed before it runs (PS3, Vita, original Xbox), a
   Lindbergh game, a Windows arcade game, a folder of files, one file. Every
   route but Lindbergh's and Windows Arcade's takes the game's own files
   (`disc::plan`), and a Switch, PS3 or Xbox 360 game's `update/` and `dlc/`
   too (`updates.h`, #181): the emulator is handed the newest update and
   every DLC (`standalone_eden.cpp`, `standalone_rpcs3.cpp`,
   `standalone_xenia.cpp`), one the server no longer lists is dropped
   (`updates::dropGone`), a PS3 game whose installed one left is installed
   again (`standalone::reinstallIfGone`), and each file gets one line in the
   log at every Play (`updates::say`), which the diagnostic report gathers
   per game. Anything else beside the game stays on the server. A Lindbergh
   game is its hard drive's whole folder, subfolders and all, a Windows
   arcade game its folder with its `<gameid>.windowsloader` file, and a
   pinball table its folder with its one `.vpx` (`pinballFolder`, #812;
   none or more than one is "Couldn't start this game"); each
   comes down as one file, the zip RomM makes of the folder or the zip or 7z
   it keeps, unpacked and noted as whole (`wholeFolder`; a pinball table's
   own machine memory copied aside in its folder before the note,
   `standalone::keepTableMemory`): a cache folder
   not noted whole is first emptied of what an earlier try left
   (`emptiesBeforeRoom`; never a kept game's, one holding saves still only
   in it, `cache::holdsSavesInPlay`, or one a Windows game is mounted from,
   `standalone::gameFolderMounted`), then room is asked
   for the download and what it unpacks to, by the sizes RomM listed
   for an archive's members, kept with the name (`cache::roomToUnpack`), else the
   download's own size again, and asked again by the archive's own index
   once it is down, after (for the two arcade kinds) the name its
   files give, learned once from RomM's list of its files
   (`lindberghprograms.cpp`: a Lindbergh game's program, a Windows game's
   id; for a game that is one zip or 7z RomM listed nothing inside, held in
   memory only and asked again at Play), has said it is no gun game. A Windows game's Windows setup is then
   built, once for every game that shares it, from the Windows files the
   firmware step brought down, with no network (`standalone.h`,
   `windowsSetup`), after room for it is asked on the console's own storage
   (`windowsSetupRoom`: the Windows files unpacked and the setup's measured
   size), "Not enough space" when there is none; the game's page says "Setting up Windows…" while it is
   (`LaunchJob::Stage::SettingUpWindows`), and "No Windows files on the
   server", "The Windows files on the server are out of date" or "Couldn't
   set up Windows" when it cannot be.
   The bytes go straight to disk: under `cache/` for a game pulled to play,
   under `roms/` for a game kept, on the console's own storage or a drive.
   Nothing a power cut may have left half written is trusted (#559): on an
   exFAT or NTFS drive a download is listed before its `.part` is renamed
   into place (`romm_http.cpp`, `fetchToFile`), and so are an unpacked
   game's files before they are stamped and, on any drive, an install's
   note (`standalone.cpp`, `writeInstalledNote`). The list (`unsettled.cpp`)
   is begun before the worker runs and settled when it ends (`launch.cpp`),
   and a list left from an earlier boot deletes what it names at that
   game's next start, so it is downloaded, unpacked or installed again.
   A folder of files asks, before its first byte, for its files and what
   the one it starts unpacks to when that is a zip or 7z the core does not
   open itself (`romfile::unpacksByName`; RomM lists nothing inside an
   archive in a folder, so its own size again), and again by the archive's
   own index before it unpacks (#767). An installed game asks for its
   files and what installing them writes; an Xbox full disc dump, once it
   is down, for the game partition it is cut to (`standalone::installRoom`,
   #768). An archive the core does not open itself is unpacked beside it
   (`romfile.cpp`, `prepareFile`), each file stamped with the archive's own
   time. A download (`fetchToFile`) or an unpacking whose write, flush or
   close the drive refuses for want of room (ENOSPC or EDQUOT, `cab::noRoom`,
   the error the write itself got) says "Not enough space", in every route
   and the firmware step; any other failure "Couldn't download this game" or
   "Couldn't open this game's file", and a firmware file that fails for
   another reason is passed over as before; a later start that finds every file at its size with that time
   skips the unpacking and its room check (`alreadyUnpacked`, #530).
   With the game on the disk, a home game that takes a light gun is known
   by what its file holds (`lightgun_games.cpp`, `lightgun::homeGame`: a
   cartridge's CRC, a disc's product code, a CD's data track when its code
   is not on the list), and `LaunchJob::homeGun` and `lightGunGame` say so,
   and a Genesis game on the list of four-player games by its cartridge's
   fingerprint too (`multitap::listed`, `LaunchJob::fourPlayerAdapter`);
   a 3DS file Azahar cannot play (an encrypted
   dump, a CIA) ends the job with its reason (`ncch.cpp`); otherwise it
   fetches what RomM holds of the game's save (`fetchLaunchSaves`;
   `saves.cpp`, `fetchSaves`): its save channels (RomM 5.5, #346), asked on
   every game file of the game as its record remembers them
   (`romm::ChannelFiles`), since a channel stays on the file it was made on
   when a file added to the game moves the one RomM makes new channels on,
   and its saves from before channels, both at once; a save of the game
   this console has not sent yet goes to RomM first and both are asked
   again (`savepush::settleBeforeStart`), so a console back from a trip
   does not play on from an older save; then the save the start continues
   from, by the one rule in `savepick.cpp` (the newest, whichever device
   or app made it; a save this console could not send first wins), and that
   save's bytes: another emulator's asked of RomM in this console's form
   and checked (`toOwnForm`), the newest this console can use as stored
   when it fails. The same for the Mii Channel of a Wii game. Then
   it marks the job Ready.
3. Each frame, `pumpLaunch` (`launch.cpp`) reads the job. A stop (Stop on
   the page's filling row, `pressStopDownload` in `downloadsflow.cpp`;
   Escape on a keyboard, `input.cpp`; Eject of the drive it is going to,
   #404) sets the job's cancel, which the worker answers at every step
   (#472); the job ends Failed, and a cancel says nothing. A failed job is
   undone (the keep record comes out; the bytes stay, to be evicted). A
   Download that was not a Play stops when the game is on disk. A game the
   person walked away from finishes quietly and does not start. A launch
   that loads no game here (these three, a core that refuses the game, an
   emulator run as a program) forgets what its press asked for: a picked
   state, Home's Resume, a start disc (`forgetLaunchAsks`).
4. The curtain comes down before the rest of the work on the frame thread
   (writing the fetched saves and loading the game), so the person sees a
   curtain, not a frozen screen; nothing behind it asks the network. A game for an emulator run as a program starts it here
   (`standalone_play.cpp`) and ends this flow; an Xbox game or a pinball
   table whose last saves are still in its folder has them taken out first (`recoverDriveSaves`,
   `startup.cpp`): to this person's folder and the server, or to the folder
   of the person they belong to, who sends them at their next start. Only a
   folder that will not give them up stops the game.
5. For a core: this person's save folder for this game and core is made, a
   folder save is written from the fetch and the starting disc chosen
   (`prepareSaveDirAndDiscs`); then the file saves (most saves) are written
   and Dolphin's settings and the Miis, all before the load
   (`restoreBeforeLoad`), which also says what each player's port holds: a
   pad's device, real Wii Remotes after the pads, and the light guns as the
   game's core takes them (#575, `lightgun::takes`, `Core::setGuns`): the
   gun's device in each port with a gun in a light-gun game the lists name
   (for PlayStation 2, a GunCon 2 in the gun's USB port, `Core::startPs2Game`),
   with the options that turn the core's gun on and its crosshair off
   (`lightgun::coreOptions`, `Core::addOptionOverrides`; MAME 0.289's
   crosshair in the game's own settings file, `mamehome::crosshairsOff`), or
   the ports a core that puts its own gun in fills itself; and in a light-gun
   game Sinden's software is asked for, its camera's seconds passing as the
   game loads (`gunaim.h`). Each restore
   writes the save the worker picked;
   a save of this console's that it replaces with another is copied to
   `saves/<platform>/<romId>/replaced/` first, one copy a game
   (`keepAside` in `saves.cpp`).
6. The core loads the game (`loadLaunchedGame`); `setUpLoadedGame` sets up
   the session; then the battery save is written into the core, and onto
   the console's own copy of it when it came from RomM and differs, with a
   Game Boy cartridge's clock (#346, step 11; `restoreClock`), and the
   start leaves its notes (`noteStart` in `saves.cpp`): the channel and
   snapshot it continued from, in the session, for the push when the game
   is left; and that snapshot as the one this console holds
   (`savemirror::Held`). A start that put RomM's save from before channels
   in place owes the game's push that brings it into a channel, and queues
   it at once (`savepush::markOldSave`, "Saves and states reaching RomM"
   step 3). Then the options the core was given are logged,
   sound and pacing open, and play starts (`startPlaying`), with the pill
   "Continuing from another device" when the console's own note, or RomM's
   when it has none, says the save was made somewhere else, and the game's
   save watched for its picture from there (`savepicture::Watch`, looked at
   once a frame from `frame.cpp`). An emulator run as a program does the
   same in `startStandalone`, its save watched from `watchStandalone`. The restore order and
   its rules are one comment on `pumpLaunch`.

### Leaving a game

`App::finishExit` (`play.cpp`), in order: a save that changed since its
last picture takes one while the game is still on screen
(`savepicture::Watch::leaving`); the time played is closed and
queued for RomM; the battery save is read out of the core and written on the
console (`syncSave`), with a Game Boy cartridge's clock, whose change alone
is no new save; the disc in the drive is remembered for the next Play,
and the drive put back on its first disc; RetroAchievements stops reading
memory; the game unloads and the core shuts down (`Core::unload`:
`retro_unload_game`, then `retro_deinit`, as RetroArch's Close Content
does); then folder saves and file saves are gathered, after both, because
that is when a core flushes them (`syncDirSave`, `syncFileSaves`, all in
`saves.cpp`); libretro MAME writes its NVRAM, settings and high scores only
in `retro_deinit`. Each of the three writes the console's copy only when the
save changed, and sends nothing. The save's picture still being made is
finished (`savepicture::Watch::finish`), and so is everything a press of Save
state or Screenshot left (`PressWriter::finish`; a PS2 screenshot's frame
before the game unloads, `framesTaken`). Last, what the session left is marked as
one snapshot owed to RomM and queued (`savepush::leave`, `savepush.cpp`),
the save with its picture,
with the states made in it, which Save state marked owed as it made them
(`savepush::markState`, from `presswriter.cpp`'s worker): no save changed and no state
made means nothing sent. Powering off or restarting mid-game
leaves through the same function (`leaveGameAtExit`). A game in an emulator
run as a program does the same when the program ends (`finishStandalone` in
`standalone_play.cpp`, and `finishInterruptedSave` in `saves.cpp` after a
power cut, the picture its sitting took read from its playing note); every
close the console asks of the program goes through `stopStandaloneGame`,
which asks gamescope for the save's picture first. A game in a core whose
save is files the core writes while it runs (DS, Dreamcast, PlayStation 2,
PSP, 3DS, GameCube, Wii, and Saturn's backup cartridge) has a playing note
of its own, written once the
start's restores are done (`notePlaying`, from `setUpLoadedGame`) and taken
away here; one a crash or a power cut left is read at the game's next start,
before its restores, and at start-up (`finishInterruptedPlay`): what the
core wrote after the note is gathered as the leave would have, unless a
file fails the save check another app's save gets, and goes up as the
session's snapshot, made when the core wrote it, so the start keeps it
rather than putting RomM's older save over it (#346, step 9).

The snapshot goes up on the upload queue's thread (`savepush::send`), into
the channel the save it was made from is in, naming the snapshot this
console holds as the current it builds on (`savemirror::Held`), or into the
person's channel named "default" when the console holds none, wherever it
is among the game's files; a push names its channel's own file, and only a
channel it makes the file RomM names for new ones. When RomM
answers that the channel moved on, it has already kept the push beside the
channel's current; the console puts it on top with a second push that sends
no bytes only if its save was made later, and never for a session that could
not use the newest save. A push of states alone goes onto the channel's
current as RomM lists it when it is sent, beside another device's newer
save, and the console's note of the save it last had stays its own; not
onto a save of another emulator's, nor from a session that could not use the
newest. A hardcore channel is never saved into: the save
goes into the person's channel named "softcore". The order, the answers and
the reasons are the head of `savepush.h`.

### A game with a friend (LinkUp)

Nothing here is on the frontend's network: each step on the wire is the program's (`linkup/`), and
the frontend asks for it over the local socket (`linkup_wire.h`, `linkupsession.cpp`).

1. **Inviting.** A press on an Online friend, then a game, comes to `linkupPickedGame` (`linkup.cpp`),
   which goes to the waiting screen and sends `invite` to the program. The game list has a system only
   when a friend can play one of its games (`inviteHasSystem` in `gridfill.cpp`, the rules in
   `linkuprules.cpp`: `friendCanPlay` leaves out a game greyed here, a Wii game that needs a Remote
   and a light-gun game, the card's `lightGun` from `catalog::Coverage`); the systems judged game by game are read ahead as the LinkUp tab opens
   (`readAheadForInvite`, from `goToDestination`). The program picks the invite's id,
   seals the game's name for that friend (`box.cpp`) and knocks (`conductor.cpp`). A game not on the drive
   starts downloading (`linkupFetchGame`).
2. **Answering.** The friend's program hears the knock on its long request (`waitLoop`), fetches the
   list, opens the box, and tells its frontend: a pill, and an Invited line. Join sends `join`, and the
   friend's program sends its first sealed word: what it can decode. The controller that pressed Join is
   player one on the friend's console to the end of the session (`players::startedBy`), and the numbers
   go back as it ends.
3. **Connecting.** Both ask the server for its STUN list and a way through its relay. The host chooses
   the codec, builds its pipeline with black frames going in (`stream_host.cpp`, because webrtcbin makes no
   offer until the encoder's caps reach it) and makes the offer. Offer, answer and candidates pass as
   sealed boxes through the server (`sendSignal`, `onSignalBox`), and from there the game does not go
   through it. A console with a cable connected makes its candidates on the cable alone (`rtc.cpp`).
   `connected` reaches both frontends.
4. **The game starts.** The host's frontend waits for the friend's first pad state, which says what motion
   sensors their controller has (a second at most, `linkupFollowGame`), seats the friend as player two with
   those sensors (`linkupSeatFriend`, a virtual SDL pad, `linkup_pad.cpp`; `players.h`) and launches as for
   any Play, led by the controller that picked the game (`linkupLead`). Before each later game the seat is made again if those sensors changed. The friend's frontend hands the television to the
   program's window, as to an emulator run as a program, and waits on top as gamescope's overlay
   (`linkupFriendHandover`).
5. **The picture is off unless the game alone is on the host's screen** (`linkupFollowGame`, before the
   frame draws): `picture` turns the capture off and drops the sound, and the friend's console says Waiting.
   Where the game sits on the host's screen passes over the reliable data channel (`linkupTellPlace`, from
   the picture's draw), and the friend's console draws black bars and the letterbox glow around it, over
   the stream's own (`LinkUpPlayScreen::drawPlace`), because the encoder turns the host's glow into steps.
6. **Presses and tilt.** The friend's frontend reads its player one's pad, tilt included (`linkupSendPad`,
   `linkup_pad.cpp`), sends its whole state to its program, and that goes over the unreliable data channel
   to the host's program and frontend (`linkupFriendPadChanged`), into the virtual pad a core reads, or
   `vpad.h` for an emulator run as a program; `tilt.h` reads the friend's tilt from that pad as from any, so
   a Switch or PS3 game gets it the way it gets a pad's on the host. Only a press keeps the session from
   its idle pause. Rumble comes back the other way.
7. **Ending.** A pause, a leave and the rest pass between the two frontends over the reliable data channel
   (`linkupFromPeer`). A game's end keeps the session (`linkupHostGameEnded`); `end` closes it, and Remote
   Play, which it stopped, comes back (`linkupSessionClosed`).

### Saves and states reaching RomM

1. A save, a state or a screenshot is written on disk, and a marker saying
   what to send is written before the upload is tried (`pending.h`; the
   markers are in `users/<id> - <name>/pending/`). A screenshot has a
   marker of its own. A game's save and its states have one marker per
   person and game, for the snapshot they go up in on RomM 5.5's save
   channels (#346, `cache::OwedPush`, written by `savepush::mark` and
   `savepush::markState`): a newer one replaces it and carries its states,
   and it is cleared only by the push that sent it. It names the save's
   picture (`savepicture.h`), a file beside it that it owns: a newer marker
   naming another deletes it, and so does the marker's clearing.
2. The upload queue (`uploader.h`) sends it on its own thread as the person
   who made it, and removes the marker when RomM has it: a screenshot
   through `romm_playdata.cpp`, a game's snapshot through
   `savepush::send` and `romm_snapshots.cpp`, which also settles what RomM
   answered ("Leaving a game", above). A start sends its game's owed push
   itself before it picks ("Pressing Play", step 2), never while the queue
   sends the same one. The save's picture goes in the same
   push as RomM's `save_screenshot` part, and RomM keeps it with the save's
   row, which is what its website shows on the channel's tile. A marker left by a crash is sent
   again at the next start (`startSync`). One that failed is sent again
   every five minutes, when the server comes back, when RomM gains save
   channels (step 4) and after a person's next upload works; one RomM refused (an HTTP 4xx) keeps its marker and waits
   for the next start or a new save of it, unless RomM no longer has the
   game: then, once the queue has tried it that start, the file goes with
   the game (`gonegames.h`). A snapshot owed for a game that is being
   played waits until the game is left: its save can be the file the core
   is writing. A save's or a state's marker from before save channels, one
   per file, becomes its game's owed push before anything is sent
   (`savepush::adoptOldSaves`, `adoptOldStates`): a save's files as its
   save, made when the console wrote them; a state as one of its states.
   States go up inside the snapshot, under the console's own name (the
   core's state tag) in slots 1 to 3, so other apps' states in it are
   carried as they are. The game's page, Load latest state and Resume offer
   the three newest under that name wherever they are on RomM (RomM's list
   of the game's states, every snapshot's and the ones from before
   channels), with the ones made here and still owed; offline, the
   console's own files (`savepush::offeredStates`). A push names those same
   three, always with the ones made since, each one RomM holds by its
   content hash, read off the console's copy, the channels' currents or the
   channel's history (`GET /api/snapshots`), since RomM's list carries
   none. The console deletes no state on RomM; RomM's own history keeps the
   older ones, and the console lets go of its copies of the ones the push
   did not name.
3. Each core's saves, where it writes them and the tag they carry on RomM are
   one table, `savetable.cpp`. An arcade game's several files (#353) go up as
   one zip with no folders in it, the only one holding anything as it is
   (`savepush.cpp`, `travelsAlone`; `catalog::bareFile` puts it back), and
   MAME 0.289's as a folder save, which is no new save when it holds what
   RomM last gave or took (`syncDirSave`), as a program's board is not
   either (Model 2, Model 3, Chihiro, Lindbergh, Windows Arcade). Chihiro's and Lindbergh's
   folders hold only the emulator's own files, no folder in it: one goes up as it is and comes back
   under the emulator's name for it, several as a zip (`aloneInFolder`,
   `SaveForm::aloneAsItIs`). A Windows arcade game's folder is this
   person's two layers, over the game's own folder (`game/`) and over the
   Windows setup (`prefix/`), and goes up as one zip of its folders: what
   the game wrote in its folder, its run folder and Wine's user folders,
   with the game's own registry keys as one file among them, less logs,
   caches and programs (`standalone::windowsSaveFile`,
   `standalone_windows.cpp`). A save goes onto a channel's
   current that holds none, so the states there go on with it
   (`savepush::send`). A battery goes up as it is, or as one zip
   with what travels beside it (#346, step 11; decided 2026-10-12): a Game
   Boy cartridge's clock, Gambatte's own `<game>.rtc` beside `<game>.srm`,
   and Saturn's backup cartridge, Beetle Saturn's `<game>.bcr`, which is
   never sent while it holds no save, beside the Saturn's own memory under
   Sigil's names, `backup.ram` and `cart.ram`, as Argosy sends them (Sigil
   matches Beetle's own names for Beetle only); a change to the clock alone is no new
   save, and a save that carries no clock or cartridge leaves this
   console's as they are (`savepush.cpp`, gather; `saves.cpp`,
   `restoreClock`). A folder save goes up as one zip, in Sigil's unit for
   its system where the console's folder differs from it (Wii, 3DS and
   Switch; `dirsave.h`, `ZipShape`): a Switch game's holds the profile's
   saves as `<title>/...` and the device's, which every profile on a
   Switch shares (Animal Crossing's island), as `device/<title>/...`, and
   never the size file Eden keeps beside a save. Which save a launch restores is one rule,
   `savepick.cpp`: the newest RomM holds for this person that this console
   can use, among the current snapshots of the game's save channels and
   the saves from before channels under the core's tag (RomM lists a
   snapshot's save among a game's saves too, with its channel named, and
   that one is never taken for an old one); this console's own copy wins
   while it is still owed to RomM, and is used when RomM has none. A
   snapshot's save is dated by the save's own row among the game's saves,
   when RomM first stored those bytes (`savepick::dateSaves`): a snapshot
   that changed only its states carries an older save. ANOTHER EMULATOR'S
   SAVE (#346, step 8), in a channel or another app's in no channel, is
   asked of RomM in this console's form, through the save library RomM
   builds in, Sigil (`fetchSaves`, `toOwnForm`): RomM converts it for the
   core as Sigil names it (`catalog::saveForm`), hands a cartridge
   system's over as stored, and says when it converts nothing for a
   system, whose file then travels as it is; the answer is checked for
   the size, the marks and a save in it (`catalog::SaveCheck`,
   `cab::passesCheck`), a battery for being no longer than the loaded
   core's as the game starts (`coreReadsBattery`). One that fails leaves
   the start to the newest this console can use as stored, and the start
   says "Couldn't use the newest save" (the session's
   `couldNotUseNewest`); one RomM says holds none of the game's saves,
   such as another app's blank memory card, is no save
   of it, and the start says nothing (`holdsNoneOfTheGame`,
   `savepick::Others::HoldsNone`). Where Sigil names a
   difference RomM does not convert yet (DS, Game Boy Advance, the Mega
   Drive family), a save handed over as stored is used only when this
   core made it, RomM's own `may_load` rule (`savepick::mayLoad`); an
   arcade game takes no other app's save at all (`OwnForm::arcade`). A
   Switch game's is the one the console converts itself (`switchsave.h`,
   `takeOtherSwitch`): RomM converts a Switch save only when it knows the
   game's title ID, which it never reads with a player's keys, so the
   console asks RomM for the save as stored, reads the ID from the game's
   dump with the keys Eden is given, and has the Sigil it carries restore
   the save for Eden; nothing about the game is written to RomM. Every
   push names the core in Sigil's spelling beside the tag. What RomM holds and the
   picked save's bytes are fetched on the launch worker (`fetchSaves`) and
   written on the frame thread (`saves.cpp`); a save of the game that lands
   on RomM between the two makes the fetch stale, and the console's copy
   stands. The game's page reads its "Saved" line through the same rule
   (`listSaves`). A start that put RomM's save from before channels in
   place brings it into the channel this console saves into, the first
   time the game is started after the update (decision 2 of 2026-11-15):
   the restores note each row they took, the rule says what goes
   (`savepick::oldSaveToCopy`), and the game's owed push names the row for
   RomM to copy (`copy_of`), no byte sent and the row left as it is for a
   console still on the old version; a save that was several rows (Sega
   CD's two) goes as one zip of them (`savepush::markOldSave`). The game's
   states from before channels go into that first snapshot with it, from
   this console's copies, as their bytes, since RomM holds them in no
   snapshot (answer 5 of 2026-11-17). It is no
   save this console owes, so the next start still takes RomM's newest, and
   it is sent only while RomM still has each row as the start took it.
4. Offline, the console uses its copy of RomM's saves and save channels as
   last seen (`savemirror.h`), so a launch decides as it would online. What
   offline will need is fetched while online: every game on the drive's
   saves, its channels, and the bytes of the save the same rule picks
   (`offline_sync.cpp`); the server is tried in the background while it is
   away, and what is owed waits as markers on disk. Back online it goes at
   once, and the save made later wins (`savepush::send`, step 2 of
   "Leaving a game"): the console's goes on top when its save was made
   after the other device's push reached RomM, else RomM keeps it beside
   the current as a branch, 30 days by RomM's
   `SNAPSHOT_BRANCH_LIFETIME_DAYS`; the save it replaces on top stays in
   the channel's history, which RomM trims to `SNAPSHOT_RETENTION` (10).
   A RomM TOO OLD FOR SAVE CHANNELS (no `SAVE_SYNC` in its heartbeat) is
   neither read nor written for a save or a state (#346, step 9; decision 7
   of 2026-11-15, answer 4 of 2026-11-17; `romm::serverTakesSaves`): a
   start goes by the copy as last seen, as offline, the game's page and
   Load latest state by the console's own states, the offline download
   fetches no save, and a push waits with nothing asked
   (`savepush::Sent::Waits`). Nothing is said on the TV. The heartbeat the
   reconnect thread asks once a minute notices the server gaining channels,
   and what waited goes at once (`App::followServer`). `savemirror.h` also
   keeps one note of the console's own, which forgetting RomM's copy
   leaves: the snapshot it holds of the game, written by a start from one,
   with the content hash of every save of the game it has held. RomM keeps
   a note of what each device holds too, but every CabinetOS console is one
   device there, so only the console's own note can tell a save another
   console made, or tell one of its own that RomM's website put back on top
   (a new snapshot with the same save inside).

### System update

1. The frontend (`updateflow.cpp`, through `update.cpp`) starts
   `cabinetos-update-check.service` with `unit::start`, by hand or weekly
   when that setting is on.
2. The unit runs `/usr/libexec/cabinetos-update check` as root, in the
   SELinux domain `unconfined_t` as Bazzite's own updater runs, so a new
   image's labels can be written: `bootc
   upgrade --check`, the size of what is missing, and the RomM version the
   new image needs, its `cabinetos.romm-needed` label (the Justfile puts it
   on every image, from `cabinetos.env`, and stops the build when
   `docs/wiki/romm.md` names another). It writes the answer to
   `/run/cabinetos-update/status`; a label it cannot read fails the check.
3. The root script decides: it reports an update whenever bootc finds a
   different image (bootc compares digests, not versions), and "ready" when
   one is already staged. The frontend shows what the file says, and between
   checks still offers a version it found earlier if that is not the one
   running. It holds back an update that needs a newer RomM than the
   server's (`update::rommFor`): "Needs RomM 5.5 or newer." and Download
   greyed out. The server's version is the newest heartbeat's from any
   client this run (`romm::heardServerVersion`), which the frontend writes
   down in `settings.json` for a start with RomM out of reach.
4. Download starts `cabinetos-update-download.service`, which checks again
   and stages the newest image; the next restart or power off applies it. An
   image newer than the one on screen that needs another RomM is not
   fetched: the script reports it as available instead, and the frontend
   decides again.

Where a console takes its updates from is set once, at the first start of a
new console, however the image reached its drive: the installer ISO, or a
disk image (`docs/decisions/2026-11-03-first-time-setup-in-the-os.md`).
`cabinetos-update-source.service` runs `/usr/libexec/cabinetos-update-source`
at the first start of each deployment, alongside systemd-sysusers, which
makes the account (`system_files/usr/lib/sysusers.d/cabinetos.conf`; its
home is `tmpfiles.d/cabinetos.conf`'s). On a console with one deployment
that does not follow a signed CabinetOS image yet, it points it at
`ghcr.io/mmagtech/cabinetos:latest`, signed, offline; every console that
updated into the image it leaves as it is.

How a change gets into that image is in CONTRIBUTING.md, "How a change
reaches a console".

### Running from a USB drive

A portable install is the disk image written to a USB drive and booted on
somebody's PC (`docs/decisions/2026-11-03-running-from-a-usb-drive.md`).
`build-disk.yml`'s `portable` type makes that file: bootc-image-builder makes
a raw disk with no account and no size (`disk_config/portable.toml`),
`ci/make-portable-image.sh` shrinks it, gives it an ISO install's boot line,
does beforehand or delays what a first start would otherwise write
(`docs/decisions/2026-11-04-portable-first-start.md`),
takes out the boot file that would add an entry to the PC's boot list, adds
the key screen a PC with Secure Boot on needs
(`docs/decisions/2026-11-04-portable-secure-boot.md`) and compresses it, and
`ci/check-portable-boots.sh` boots the result in a VM, with Secure Boot on and
with it off, and fails the run unless both reach first run
(`docs/decisions/2026-11-03-portable-disk-image.md`).
What tells a portable apart at run time is one test, `cabinetos-system-disk portable`: the drive
the system is on can be unplugged (the console's own test,
`storage::isExternalDevice`). Then, at each start:

1. udev runs `/usr/libexec/cabinetos-system-disk` on every drive
   (`90-cabinetos-system-disk.rules`). The console's own drive was hidden from
   udisks already (#223); on a portable every drive of the PC that cannot be
   unplugged is too. The console mounts, lists and formats only what udisks
   does not ignore (`drives.cpp`, `consider`), Steam's Storage page leaves it
   out, and Steam is given libraries only on drives the console mounted
   (`cabinetos-steam-libraries`).
2. `cabinetos-grow-root.service`, early, grows the system's partition and
   filesystem into free space directly after it (`cabinetos-grow-root`); after
   the first start it finds none.
3. On a start with no time zone, chrony does not start
   (`chronyd.service.d/50-cabinetos.conf`). First run opens at the time zone;
   the city chosen starts `cabinetos-timezone@<zone>.service`
   (`68-cabinetos-timezone.rules`), which sets the zone and reads the system
   clock again from the PC's clock, which stays in local time
   (`system_files/etc/adjtime`), and leaves that clock alone.

An install from the ISO is on the PC's own drive and has the installer's
zone and clock setting, so none of this happens there.

## 4. Where to look for the most common changes

| To change | Look in |
|---|---|
| Words or layout on a screen | the screen's file (section 1), its numbers in `design.h`; judged on the television |
| A Settings row | `settingsflow.cpp` (the rows and what each does), the feature's `*flow.cpp`, docs/SETTINGS.md; a row or a panel's answer coming or going glides in `settings.cpp` (`setCategories`) and `choice.cpp` (`replace`), by `glide.h`, `--rows-glide-test` |
| What a button does, or where it goes | `input.cpp` (who gets the event), `nav.cpp`, `actions.cpp`; then About, How to, `docs/wiki/navigation.md`, the printable guide (`docs/wiki/controls.html`, made into `controls.pdf`), and the instruction booklet (`docs/wiki/booklet.html`, made into `booklet.pdf`) |
| Which core plays a platform | `catalog.cpp` (the platform table), `savetable.cpp` (its saves' tag); for an arcade game, `arcadematch.cpp` and `cores/arcade-sets.sh` (`docs/decisions/2026-10-28-arcade-emulator-from-the-zip.md`), for MAME 0.289's pins `cores/fetch-mame.sh`, for sm2-emu's `cores/build-sm2emu.sh`, for Supermodel's `cores/build-supermodel.sh`, and for xemu-chihiro's `cores/build-xemu-chihiro.sh` |
| An option the console sets on a core | `coreoptions.cpp`, `quality.cpp`, `sysopts.cpp`, `wii.cpp` (Dolphin's rumble for Wii) and `vectrexsheets.cpp` (the Vectrex picture fitted to its sheet): the five sources `launch.cpp` merges, in that order, with a test's `--core-option` laid on top of all five by the core host (`Core::setCommandLineOption`), and `--check-option-tables` checks against `cores/options/` (`optcheck.cpp`); a libretro core in `catalog.cpp`'s table with no list there fails it |
| The shape a game is drawn in, or a picture of it made in | `core_picture.cpp` (`cab::shownAspect`, the shape, and `cab::pictureSize`, a picture's size; `Core::readFrame` reads the frame and `cab::finishFrame`, on any thread, makes the picture of it; `Core::snapshot` is both at once), `play.cpp` (`App::drawGamePicture` draws the game); PCSX2's frame comes in its shape (`frontend/ps2/CabinetPS2Host.cpp`, `ReadBackFrame`); `docs/decisions/2026-11-23-a-game-is-shown-in-its-emulators-shape.md` |
| A new libretro core | `cores/build-core.sh` (a `case` arm, and any patches in an `if [ "$CORE" = <core> ]` block of its own; its name there is the core's name everywhere, and the file is that name without a trailing `_libretro`, plus `_libretro.so`; nothing else in that file changes, or CI rebuilds every core: `ci/core-cache-key.sh`), `build-core.yml`'s list, the two counts of 23 (`ci/stage-image-payload.sh`'s `EXPECTED` and `build_files/install-frontend.sh`), `cores/options/<core>.txt` (made from what `tools/core-options.c` prints for the built core; `cores/check-options.sh` runs it), `catalog.cpp` (the platform's row; the table is positional, read its struct first), `savetable.cpp` (its two tags), `coreoptions.cpp`, `achievements.cpp`'s console table for a new system, `docs/wiki/systems.md`, and the licences (CONTRIBUTING.md, "Duties") |
| Moving a core's pin | its `COMMIT` in `cores/build-core.sh`; in the same commit `cores/options/<core>.txt`, and the same commit in `licences/SOURCES` (then `tools/fetch-licences.py`) and `docs/LICENCES.md` |
| An emulator run as a program | `standalone.h`, its `standalone_<name>.cpp`, its `build_files/install-*.sh` or `system_files/usr/share/cabinetos/flatpaks.list`, its row in `catalog.cpp` |
| The RPCS3 team's settings for a PS3 game | `build_files/rpcs3-config-database.json`, the snapshot of RPCS3's per-game settings database, refreshed by `tools/fetch-rpcs3-config-database.py` only when RPCS3's pin moves (CONTRIBUTING.md, "Duties"), with the pin it was taken against in `build_files/rpcs3-config-database.pin`, which `ci/check-rpcs3-snapshot.sh` and the image build hold to the pinned one; `build_files/install-rpcs3.sh` puts it beside RPCS3, and `standalone_rpcs3.cpp` (`prepareRpcs3`) copies it into RPCS3's config folder before every start; `docs/decisions/2026-11-06-rpcs3-settings-database-snapshot.md` |
| What an emulator may reach on the network | `netblock.cpp` (inside the program), `standalone.cpp` and `standalone_xemu.cpp` (programs: bwrap, `flatpak run --unshare=network`); `docs/decisions/2026-10-26-emulators-get-no-network.md` |
| A RomM request or field | the client (`romm.h`, `romm_*.cpp`, `romm_types.h`); RomM's documentation and behaviour decide; the map of every request is #398's Part 5, section 48 (the audit's comments on #398 each start "Audit, Part N", and sections are numbered across the parts) |
| What Home and the Library show, or when they ask RomM again | `library.cpp` (`readLibrary`, what is asked; `putLibrary`, what is built; `showPlayable`, Home's rows from what plays now), `libraryrefresh.cpp` (when, Home's highlight, and following the light guns), `libraryscreen.cpp` (`refresh`, the Library's), `glide.cpp` (how they move there); `--library-refresh-test` holds each case |
| Saves and states | `savetable.cpp` (what and where), `saves.cpp` (gathering and restoring), `savepick.cpp` (which save a start continues from), `savepush.cpp` (the snapshot a game's save goes up in when it is left, and RomM's answer), `savepicture.cpp` (the save's own picture), `states.cpp`, `presswriter.cpp` (what Save state and Screenshot leave on the drive), `statefile.cpp` (what a state file holds), `uploader.cpp` (the queue), `pending.cpp` (the markers), `romm_playdata.cpp` (the requests), `standalone_play.cpp` (emulators run as programs) |
| Something in the image (a package, a unit, a rule) | `build_files/`, `system_files/`; an image build, so it is proven on `testing` |
| Which output plays the sound (the TV, headphones, a speaker or jack that cannot sense a plug, a backup while the TV's is gone) | `system_files/usr/share/wireplumber/scripts/cabinetos-sound-output.lua` (the rule, and why each step exists), `system_files/usr/share/wireplumber/wireplumber.conf.d/60-cabinetos-sound-output.conf` (what else the rule needs, and how it loads), `build_files/sound-output-rule.sh` (the build fails if a WirePlumber update changes what the rule stands on) and `build_files/sound-backup-output.sh` (pipewire-pulse started at login, so PipeWire's Dummy Output catches the sound while the screen sleeps or the TV is off; the build fails if PipeWire moves either); `docs/decisions/2026-11-04-one-sound-rule.md`; `docs/decisions/2026-10-26-sound-backup-output.md` |
| Wi-Fi's background scans and power saving | `system_files/usr/lib/NetworkManager/dispatcher.d/50-cabinetos-wifi-scans` (the scan rule set after each connect, and why), `system_files/usr/lib/NetworkManager/conf.d/50-cabinetos-wifi.conf` (power saving off), `build_files/wifi-scan-rule.sh` (the build fails if NetworkManager or wpa_supplicant moves what either stands on); `docs/decisions/2026-11-08-wifi-scans-and-power-saving.md` |
| Something the console must do as root | a script in `system_files/usr/libexec/`, its unit, a polkit rule naming the unit, `unit::start` from the frontend, and a status file |
| A Sinden light gun | What the console does with it: `lightgun.cpp` (finding the guns, reading them, their buttons in the menus and in a game, the rear right button's tap and hold, gun 1 and gun 2 and their swap, each gun's sight, the D-pad hold, the Recoil switch), `settingsflow.cpp` (Settings, Controllers' Light guns row, under Wii Remotes, while a gun is in its seat; focus on it as it goes passes to the row that takes its place, `SettingsScreen::setCategories`), `gunpanel.cpp` (the panel it opens: each gun as Light gun and Make player N, Recoil, Calibrate), `guncalibration.cpp` (the calibration screen), `guncamera.cpp` (each gun's camera exposure, kept per gun and TV, and whether it streams), `gunaim.cpp` (Sinden's software started and stopped as a gun's aim is wanted and whenever what a gun should hold changes, its coming or the Recoil switch, and each gun aimed or not), `batteryrow.cpp` (G1 then G2 in the top bar, left of the pads, for each gun in its seat, a drop's three seconds included, coming and going as the pads do), `play.cpp` (`followGunsInGame`: the pause hold, the calibration hold, a gun plugged in mid-game, the border, when the cameras are kept, whether a gun's aim is wanted; `gunGameHasScreen`: a light-gun game has the screen, a core's or an emulator of its own's; `readGameInput`: the aim laid onto the picture; `drawGamePicture`: the screen look drawn flat while the border is up, from `looks.cpp`'s settings), `core_input.cpp` (`Core::setGun`, libretro's light gun, and PlayStation 2's; `gunPresses`, gun 1 pressing the pad beside it, rule 4), `launch.cpp` (`lightgun::takes`, each game's gun rules: each gun's device in the port its core takes it in, in a home game only once a gun started it or that gun's trigger brought it in (`lightgun::gunsWaitForTrigger`, `LaunchJob::startedByGun`), in the port of the pad beside gun 1 only once its own trigger brought it in, on the 3DO where whoever started the game puts it (`lightgun::portsFor`), as the home list's gun word says, or the ports a core that puts its own gun in fills itself; a PS2 gun game by the home list or PCSX2's own GunCon 2 table, drawn by the console when a gun starts it; MAME 0.289's crosshairs off in the game's own settings file, `mamehome.cpp`; and Sinden's software asked for as a light-gun game loads), PlayStation 2's GunCon 2 (`ps2.cpp`, with `ps2::widescreenFor`, a GunCon 2 game never given PCSX2's widescreen patch; `pausemenu.cpp`, no Widescreen row in one; `ps2window.cpp`, the border over PCSX2's own window when a gun comes mid-game; `frontend/ps2/CabinetPS2Gun.cpp`, the GunCon 2 in each USB port with a gun, its aim, its buttons, the rear right its calibration shot; `frontend/ps2/compile.sh`, PCSX2's table of GunCon 2 games read at the pin), `lightgun_games.cpp` (which home games take a gun and which gun, by what their files hold, from `/usr/share/cabinetos/light-gun-games.txt`, made by `tools/light-gun-games.py`; `docs/decisions/2026-11-28-home-light-gun-games-by-fingerprint.md`; its `cartridgeFingerprint` is also how `multitap.cpp` knows a Genesis game on the four-player list), `arcadematch.cpp` (`setGunReady`: an arcade gun game plays only in an emulator handed a gun, and only while one is plugged in), `detail.cpp` (`followControllersOnDetail`: an open game's page asks that again as a gun comes or goes, Play or *Needs a light gun*), `system_files/usr/lib/udev/rules.d/72-cabinetos-light-gun.rules` (the gun kept from gamescope and SDL, and the virtual guns marked a gun and given to the console's user); over an emulator of its own, `standalone_play.cpp` (the guns handed to a light-gun game, a home one, PS3, only when a gun's press on Play started it, the border on the console's window over it, the calibration screen over it, `openStandaloneCalibration`, and Sinden's software asked for as it starts), `vgun.cpp` (the virtual guns that game's program reads) and each program's file for what its settings say of them (`standalone_sm2emu.cpp`, `standalone_supermodel.cpp`, `standalone_chihiro.cpp`, `standalone_windows.cpp`, `standalone_lindbergh.cpp`, and `standalone_rpcs3.cpp`, whose Move reads the virtual guns in a layout of RPCS3's codes, in a world where no other mouse is one); `docs/decisions/2026-11-27-light-gun-rear-right-on-release.md`, `docs/decisions/2026-11-27-light-gun-border-stays-for-the-game.md`, `docs/decisions/2026-11-28-gun-games-drawn-flat.md`, `docs/decisions/2026-11-28-no-crosshair-in-light-gun-games.md` (the emulators' crosshairs off: FinalBurn Neo's, FCEUmm's, Snes9x's, Beetle Saturn's, Flycast's and Opera's in `coreoptions.cpp`, MAME 2003-Plus's by `lightgun::coreOptions`, MAME 0.289's in `mamehome.cpp`, the board programs' in their settings), `docs/decisions/2026-11-28-light-gun-pump-is-the-second-button.md`, `docs/decisions/2026-11-28-mame-crosshair-off-in-the-games-settings.md`, `docs/decisions/2026-11-28-light-gun-port-from-the-core.md`, `docs/decisions/2026-11-28-light-gun-presses-the-pad-beside-it.md`, `docs/decisions/2026-11-28-master-system-light-phaser-port.md`, `docs/decisions/2026-11-28-saturn-gun-games-show-the-whole-picture.md`, `docs/decisions/2026-11-29-home-guns-placed-by-who-starts.md`, `docs/decisions/2026-11-28-no-widescreen-in-guncon-2-games.md`, `docs/decisions/2026-11-28-ps2-gun-game-drawn-by-the-console.md`, `docs/decisions/2026-11-28-ps2-gun-rear-right-is-the-calibration-shot.md`, `docs/decisions/2026-11-28-light-guns-numbered-as-controllers.md`, `docs/decisions/2026-11-28-light-guns-for-emulators-of-their-own.md`, `docs/decisions/2026-11-28-light-gun-border-over-a-program.md`, `docs/decisions/2026-11-28-ps3-guns-as-playstation-move.md`, `docs/decisions/2026-11-28-light-gun-camera-sets-itself.md`, `docs/decisions/2026-11-28-light-gun-calibration-screen.md`, `docs/decisions/2026-11-28-sinden-runs-only-while-aimed.md`. Sinden's software, which aims it (which gun and camera a copy drives, its settings, its world, a copy restarted when it does not stream from its camera or its camera leaves USB): `system_files/usr/libexec/cabinetos-sinden` (the launcher: the gun's camera, the settings it changes, recoil as the console's Recoil switch says, the world it builds, the watch that stops a copy not streaming from its camera, the wait before a start after failed ones), `system_files/usr/lib/systemd/system/cabinetos-sinden@.service` (one copy per gun, started and stopped by `gunaim.cpp`, stopped with its serial port, restarted when it stops) and `system_files/usr/share/polkit-1/rules.d/70-cabinetos-sinden.rules` (the console may start and stop it), `build_files/install-sinden.sh` (Mono, and Sinden's files pinned); `docs/decisions/2026-11-27-one-sinden-copy-per-gun.md`, `docs/decisions/2026-11-02-sinden-software-in-the-image.md`. Its buttons on the screen and the page: How to (`about.cpp`), `docs/wiki/navigation.md` (the two holds in a game), `docs/wiki/light-guns.md` (everything a player needs about the guns) and the printable guide |
| LinkUp | the words and screens: `linkuprules.cpp`, `linkupscreen.cpp`, `linkup.cpp`; a session: `linkupsession.cpp`; anything on the network or a key: `linkup/`, and what it says to a server is `PROTOCOL.md` in MMagTech/cabinet-linkup; the stream's settings: the top of `stream_host.h`, `stream_friend.h` and `friend_sound.h`, and #654's third comment for why each is what it is |
| A Game events message or field | `gameevents.cpp` (the messages: a field is added, never renamed or removed, and a break is `format` 2), `gameevents_test.cpp` (every field is checked there), `docs/decisions/2026-11-15-game-events.md` |
| A command-line flag or a self-test | `cli.cpp` (the flag), `probes.cpp` (where a probe or test is called), the feature's own file for its test (`players.cpp`'s `players::test`), `selftests.cpp`, `testhooks.cpp`. There is no test framework: a test is a flag that exits with 0 when it passes |

## 5. Decisions, and why

Each with where it is recorded.

- **Screens return Actions; the App acts.** So a screen cannot start a
  download by accident (main.cpp's and screens.h's headers).
- **One program, which owns the frame and hosts the cores itself**, instead
  of a skin on RetroArch or another frontend (docs/PROJECT.md, "Constraints
  and principles", 4; "How Cabinet hosts cores").
- **Big emulators run as programs, played as games** (docs/PROJECT.md, open
  question 32).
- **Pulled games are a cache; kept games stay** (docs/PROJECT.md, "The
  backend model"; `cache.h`), until RomM no longer has the game
  (`docs/decisions/2026-11-01-game-gone-from-romm.md`).
- **Home and the Library ask RomM again while the console is on**, only when
  somebody is looking, and change in place
  (`docs/decisions/2026-11-23-library-keeps-up-with-romm.md`).
- **gamescope, not Bazzite's gamescope-session-plus** (cabinetos-session's
  header; docs/PROJECT.md, open question 3).
- **The on-disk layout** (docs/PROJECT.md, open question 18; `storage.h`).
- **Vulkan first in the core host** (docs/PROJECT.md, open question 20).
- **The tested image is what ships**; a merge promotes it instead of building
  again (docs/SETTINGS.md, System, "THE TESTED IMAGE IS WHAT SHIPS").
- **Updates are signed, and the console checks** (`build_files/require-signed-updates.sh`).
- **First-time setup is the image's, not the installer's**: the account and
  the update source, so the ISO and a disk image share one copy
  (`docs/decisions/2026-11-03-first-time-setup-in-the-os.md`).
- **A portable install leaves the PC alone**: its drives hidden through
  udisks, its clock in local time, the time zone asked on first run
  (`docs/decisions/2026-11-03-running-from-a-usb-drive.md`), and no boot entry
  written into its firmware (`docs/decisions/2026-11-03-portable-disk-image.md`).
  The one thing that can stay is the key a tester enrols on a PC with Secure
  Boot on (`docs/decisions/2026-11-04-portable-secure-boot.md`).
- **No emulator settings page; three picture levels** (docs/SETTINGS.md, "The
  screen"; `quality.h`).
- **Settings, as built** (docs/PROJECT.md, open question 31; docs/SETTINGS.md
  is the final state).

## 6. Known gaps

- **The frame thread loads the core at the press** (`beginLaunch`, 10 to
  80 ms measured) and loads the game behind the curtain (`pumpLaunch`). The
  game's saves have come from the launch worker since #481; nothing behind
  the curtain asks the network (`launch.cpp`, `saves.cpp`).
- **RomM paths spelled outside the client:** the firmware and one-file game
  downloads (`launch_routes.cpp`), `probes.cpp`, the manual (`manual.cpp`),
  avatars (`startup.cpp`), a cover's address in a log line (`image.cpp`) and
  the cover cache's key (`covercache.cpp`). They should move into the client.
  `ci/check-romm-paths.sh` lists them and fails a pull request that adds
  another.
- **CI runs the option tables and the self-tests `ci/run-self-tests.sh`
  lists;** the tests it names as needing a screen, a core, a game or a server
  are run by hand. No Python is tested, and neither are
  `tools/` and `disk_config/`.
  A pull request to `main` never builds the cores, `frontend/ps2`, Cemu,
  sm2-emu, Supermodel, xemu-chihiro, Sunshine or the image, so a fault there first shows at the maintainer's
  testing push, including a core's options list that no longer matches
  (`cores/check-options.sh` runs inside the core build).
- **No test framework and no single local check command:** a test is a flag
  in the shipped program. The compiler's warnings are listed, not counted
  against a baseline.
- **Some test tools lean on state the maintainer set up by hand** on his
  console: `tools/ui-loop.sh` (a folder of cores and the builder image),
  `tools/check-applied.sh` (the builder image) and the disc rig
  (`tools/disc-rig/README.md`). Their machines come from the environment
  (CONTRIBUTING.md, "Running and testing").
- **A fork's image carries the project's key and image name until the fork
  edits them:** they are written into tracked files (CONTRIBUTING.md,
  "Generate a signing key", lists them).
- **A test stand-in is not in the repository:** the frame-time tool many
  comments cite as `frames.py`. (`racemock.py`, which `--romm-race-test`
  needs, is `tools/racemock.py` since #488.)
- **Not built yet:** choosing a different core for a game, and exporting
  (`detailscreen.cpp`'s note).
- **The test instruments ship in the program**, run only by a flag.
- **A scratch `--storage-root` does not isolate a run on a console:** the
  sign-in tokens and the PIN live in `~/.config/cabinetos/` and Remote
  Play's files in `/var/lib/cabinetos`, whatever the storage root
  (`accounts.cpp`, `remoteplay.cpp`), so a headless test on a signed-in
  console acts as that console's person. A scratch `HOME` and
  `CABINETOS_DRIVES` separate the sign-in and the drives, and
  `CABINETOS_LIGHT_GUNS` at an empty folder the console's light guns
  (CONTRIBUTING.md, "Running and testing"); Remote Play's files stay.
- **No documented way to run your own build on your own console**, and the
  environment variables a run off a console needs (`CABINETOS_SHADERS`,
  `CABINETOS_PAD_DB`, `CABINETOS_ASSETS`, `CABINETOS_STORAGE`,
  `CABINETOS_DRIVES` and others; `grep -n 'getenv("CABINETOS_' frontend/src/*.cpp`)
  are written down nowhere.
- **Positional data that an ordinary edit can break silently:** the App's
  member order (app.h) and the rows of catalog.cpp's table.
- **Building leaves files in the tree:** the Makefile writes `.o` and `.d`
  files beside the sources, not in `build/`; git ignores them
  (`frontend/.gitignore`).
- **The faults the audit recorded** are on #398, Parts 3 to 5, and become
  pull requests or issues next.

## 7. Where the docs and the code disagree

None is known. The audit (#398, Part 5 sections 44 and 45) found the two
apart in many places. The docs tidy (#427, "Docs tidy: every doc true to the
code, or marked as history (#398)", 2026-10-17) put the docs right, and moved
what describes the project as it was to `docs/history/`. The code comments
it left were put right by 2026-11-03.

`docs/PROJECT.md` is frozen, so an old line there can still differ from the
code; its index gives where each question ended. A disagreement found from
now on is fixed in the same pull request, or listed here until it is.

## 8. What leans on other projects

Everything CabinetOS has built that works only because another project
behaves a way it does not promise: a patch to its source, a settings key or
file it does not document, its output or its log read as text, the name of
one of its settings, a file laid over one of its own. Public, documented
interfaces (libretro, SDL's API, D-Bus services, RomM's API, a program's
documented settings) are not listed, and neither is a package or library
simply being there, which the image build asserts (`build_files/require-*.sh`,
`build_files/build.sh`, the `ldd` checks in each `install-*.sh`). Started
2026-10-21 (MMagTech asked for one place to read when an upstream moves);
the rule for adding a row is CONTRIBUTING.md, "Duties that come with some
changes".

Each row says where it is checked when that project moves, and what moves
it:

- **The Bazzite base** moves by the monthly base-update pull request.
  `ci/check-base-update.sh` checks some things itself (gamescope's flags,
  the builders' Fedora, the strip lists); the rest are lines in
  `ci/base-watch.txt`, which the pull request lists for the areas it
  changed: `log:` lines `tools/base-checks.sh` runs on the reference
  console, and `tv:` lines for MMagTech.
- **A pin of ours** (a core, PCSX2, an emulator, Sunshine, a Flatpak)
  moves only when somebody edits it. Patches are asserted, so a pin move
  that breaks one stops the build; the rest is gone through by hand, from
  these rows, when the pin moves. The Flathub ones, Flathub's Mesa among
  them, are put in place on each console by `cabinetos-flatpak-setup`, and
  `ci/check-flatpak-pins.sh` fails on the 1st of each month while one is near
  the end of the few builds Flathub keeps. Sigil's
  (`frontend/third_party/sigil`) follows RomM's, and
  `ci/check-sigil-follows-romm.sh` fails on the 1st of each month when the
  RomM the console needs builds in a newer commit.
- **Terra's Steam session** floats: every image build installs terra's
  latest (`build_files/install-steam-session.sh`).
- **Steam's client** updates itself, whenever it likes, and
  **RetroAchievements' server** moves on its own. Nothing can check either
  ahead.

"Not checked" means a change shows first on a television or in a player's
report.

### Moved by the Bazzite base

The area named is the one in `ci/base-watch.txt` whose checks a change asks for.

| What | Leans on | Checked when the base moves |
|---|---|---|
| gamescope's capture takes a size asked for in its own field | `linkup/capture.cpp` asks for 1080p on a larger screen in gamescope's custom PipeWire property 0x70000 (`pipewire_gamescope.hpp`). Asked any other way, its node goes away until a restart | Not checked. A wrong answer shows as no picture on a friend's console |
| gamescope can crash when a capture stops mid-frame | `linkup/capture.cpp` turns the capture off and waits before it disconnects (0 of 120 crashed). OpenGamingCollective/gamescope#23 has the fix, and is not in our gamescope | `check-upstream-fixes` lists it until it lands |
| GStreamer's Vulkan library cannot draw in an X11 client | The friend's picture is OpenGL on a measurement (#654's fourth comment), because Fedora builds it for Wayland only | `ci/base-watch.txt`, LinkUp: fails the day it links libxcb, which means measure again |
| Each Sinden gun's world and its watch (#575) | `udevadm info -q symlink` listing every link a node wants, even one another gun's node won (both of Sinden's guns here share one serial number, so one `by-id` name), which `cabinetos-sinden` makes again in the gun's own `/dev`; bwrap laying an empty folder over another gun's device in `/sys`, a read-only folder of links over each `/sys` list of the gun's and camera's kinds of device and over `/sys/dev/char`, and a file over `/proc/bus/input/devices`, and mounting a `/proc` of its own, which `ProtectKernelTunables=` and `ProtectKernelLogs=` would stop; udev's records in `/run/udev/data` named `c<major>:<minor>` for a node and `+<subsystem>:<name>` otherwise, and a node's record holding `USEC_INITIALIZED` once udev has finished the node, which `cabinetos-sinden` asks for before a start since udev's news never reaches a unit with a network of its own; a gun's camera being the SindenCam on the gun's own USB hub; a process's mapped camera buffers in its `/proc/<pid>/maps` and its CPU time in its `stat`, read from outside its world; the unit's processes in its cgroup's `cgroup.procs`; systemd keeping the runtime folder across the unit's own restarts (`RuntimeDirectoryPreserve=restart`) and removing it when the unit stops, so the count of failed starts kept there starts again at a replug and when the console stops it; systemd's own udev rule (`99-systemd.rules`) making every tty a device unit, which each copy's unit binds to (`BindsTo=`), since no rule of ours does; polkit's `unit` and `verb` for `manage-units` (`70-cabinetos-sinden.rules`); a camera's USB video streaming interface (class 0e, subclass 02) at an alternate setting other than 0 while it streams and 0 while it does not, which `gunaim.cpp` reads as Sinden's software aiming the gun (`guncamera.cpp`, `streams`; 3 and 0, read on the reference console); `lsusb`, `udevadm` and `v4l2-ctl`, which Sinden's software runs | `ci/base-watch.txt`, Sinden light guns: every copy the console started this boot streamed from its camera, and none runs while the console wants none, past the 30 s a copy may take to load a gun's settings. The build fails if a command is gone (`build_files/install-sinden.sh`). Not checked: the streaming interface, which shows as a gun that never aims, `[gunaim]` never saying it is aimed |
| LinkUp's connection setup (ICE) | `libnice-gstreamer1`, GStreamer's libnice elements, which the base does not carry: `build_files/install-linkup.sh` adds the package and fails the image build when `nicesrc` or `nicesink` is missing | The install script's element check, in the image build |
| gamescope's command line | Every flag and backend `cabinetos-session` and `cabinetos-steam-download` pass | `ci/check-gamescope-flags.sh`, in the base-update pull request itself |
| The screen's sleep, a Vita game's touch screen, Remote Play's picture, the TV's size kept across restarts, the TV a light gun's camera is kept for while no TV answers, screenshots of games run as programs | gamescope's own settings, by name: `drm_sleep_external_screen` (`idle.cpp`, `cabinetos-remoteplay`), `touch_click_mode` 4 and 1 (`vtouch.cpp`), `composite_force`; `GAMESCOPE_PATCHED_EDID_FILE`, `GAMESCOPE_MODE_SAVE_FILE` and `gamescopereaper` (`cabinetos-session`), the copy of the EDID keeping the TV's maker, product code and serial number as the TV gave them (`guncamera.cpp`, tvNow; read on the reference console, 2026-11-28); `gamescopectl screenshot`, which returns before its file is written (`states.cpp`). The console reads gamescopectl's exit as "gamescope took it", which says only that gamescope answered | `log:` (The picture on the TV): the names. Not checked: what 4 and 1 mean, the screenshot's timing |
| The pause menu over a PS2 game or a game run as a program | The `STEAM_OVERLAY`, `STEAM_INPUT_FOCUS` and `GAMESCOPE_NO_FOCUS` properties, gamescope placing a window when it maps (`overlaywin.cpp`), a transparent window, 30 clear frames before it shows (`standalone_play.cpp`) | `tv:` (The picture on the TV): the pause menu over a PS2 game; `tools/gamescope-overlay-test.sh` by hand |
| Smooth frames | gamescope keeping one picture waiting, so every emulator is given vsync (`standalone_*.cpp`, `frontend/ps2/CabinetPS2Host.cpp`); the refresh SDL reports under it (`pace.cpp`); a new emulator window taking the screen by itself; gamescope ending with its program, so the console restarts itself in place (`startup.cpp`) | `tv:` One heavy game. Frame times are measured by hand |
| PS2's own window, and closing an emulator politely | SDL choosing X11 under gamescope and `GAMESCOPE_WAYLAND_DISPLAY` (`ps2window.cpp`); Xwayland listing each emulator's window under the root with `_NET_WM_PID` and `_NET_WM_NAME`, and `WM_DELETE_WINDOW` (`xtitles.cpp`) | Not checked: PS2 falls back to copying frames, and a close to SIGTERM, without a word |
| Which output plays the sound | Three steps between WirePlumber's own (`system_files/usr/share/wireplumber/scripts/cabinetos-sound-output.lua`): the list its default output is picked from, where a program's sound goes with no default, and which profile a card takes; its settings (`system_files/usr/share/wireplumber/wireplumber.conf.d/60-cabinetos-sound-output.conf`); PipeWire making the TV's output again at start, which `volume.cpp` waits for | The image build stops if a file those steps stand on changes (`build_files/sound-output-rule.sh`); `log:` and `tv:` (Sound) |
| The console's sound coming back after the screen sleeps or the TV is off (#228, "Sound can die until a restart") | pipewire-pulse's unit, `/usr/lib/systemd/user/pipewire-pulse.service`, started at login by a link the image build makes beside it in `default.target.wants`; and `/usr/share/pipewire/pipewire-pulse.conf` loading `module-always-sink` by default (its `pulse.cmd` line with the condition `pulse.cmd.always-sink = !false`), which makes Dummy Output whenever no other output exists, so SDL moves the console's sound off the TV's dead output | The image build stops if the unit or the file is gone, if that line is no longer in `pulse.cmd` as at PipeWire 1.6.9, or if anything sets the property or changes `pulse.cmd` (`build_files/sound-backup-output.sh`); `log:` (Sound): pipewire-pulse runs. Not checked: the sound moving to Dummy Output and back, which needs the screen put to sleep and woken |
| The volume keys | `wpctl get-volume`'s "Volume: 0.50" and `set-volume` (`volume.cpp`); every key device readable through systemd's seat rules, after `system_files/usr/lib/udev/rules.d/71-cabinetos-key-devices.rules` | `log:` (Sound; the TV must be awake) and `log:` (Kernel and startup) |
| A PS3 player's tilt reaching RPCS3 (#683) | udev's input_id marking a device with the accelerometer property `ID_INPUT_ACCELEROMETER`, and systemd's seat rules turning the tag that `system_files/usr/lib/udev/rules.d/71-cabinetos-motion-devices.rules` gives each motion device into the console's access, so RPCS3, running as the console's user, can open it (`vpad.cpp`) | `log:` (Kernel and startup): `--motion-device-test` makes two and opens them |
| A Switch, Wii U or Vita player's tilt reaching Eden, Cemu or Vita3K (#669) | The kernel's PlayStation driver, hid-playstation, taking a `/dev/uhid` device with the DualSense Edge's id (its id table), asking it feature reports 0x05, 0x09 and 0x20 in that order, applying 0x05's calibration to every input report 0x01 as its source at 7.2.11 does (`dualsense_get_calibration_data`, `dualsense_parse_report`), and making a gamepad, a "Motion Sensors" device and a touchpad that share one uniq, the address report 0x09 gives, each at the resolutions it declares (8192 a g, 1024 a degree a second); uhid itself; udev's `ID_INPUT_ACCELEROMETER` on the motion device, which `system_files/usr/lib/udev/rules.d/71-cabinetos-motion-devices.rules` turns into the seat's access only for a stand-in whose address says it carries a pad's tilt; and SDL's Linux joystick code pairing a sensor device to a pad by uniq, scaling its axes by the node's resolution, and finding no sensors on a pad whose sensor device it cannot open (`ConfigJoystick`), the same in Eden's 3.2.30, Cemu's 3.4.10, Vita3K's 3.4.16 and the console's 3.4.18 (`vdualsense.cpp`) | `log:` (Kernel and startup): `--dualsense-test` makes two for real, one for a pad without sensors, and reads them back through SDL as the emulators' does. Not checked: each emulator's own SDL, seen as a game's pad lying still |
| Sound controllers kept awake | tuned's post-loaded profile, read only from `/etc`, and its audio plugin (`system_files/usr/lib/tuned/profiles/cabinetos-audio/tuned.conf`) | `log:` (Power) |
| Games on Bazzite's own tuned profile | tuned's `switch_profile` and the names `balanced` and `throughput-performance-bazzite` (`powerprofile.cpp`) | `log:` (Power) |
| Picture quality's Auto | amdgpu's `pp_dpm_sclk`, cpufreq's and the topology's files (`gpu.cpp`, `cpus.cpp`) | `log:` (Kernel and startup) |
| The GPU games draw on, with two (#659) | Mesa giving one GPU the same UUID in GL (`GL_DEVICE_UUID_EXT`, GL_EXT_memory_object) and in Vulkan (`VkPhysicalDeviceIDProperties`), which is how the screen's GPU is matched (`vkbridge.cpp`, `gpu.cpp`); the loader listing devices in one order for every process, which is how Xenia is told its device by number (`standalone_xenia.cpp`) | `--gpu-choice-test` in CI, for the rule; `log:` (Kernel and startup): the `[gpu]` line names the GPU and why. Not checked: a PC with two GPUs, which the reference console is not; seen as the `[gpu]` line saying the screen's GPU is not among the Vulkan devices |
| Controller drivers loaded at boot | The kernel's module names, and its list of pads that wait for their own driver (`system_files/usr/lib/modules-load.d/cabinetos-controllers.conf`) | `log:` No service failed to start (Kernel and startup); `series:` Controllers lists the list's changes, for when the file can go |
| A real Wii Remote kept for the bridge | no base rule after ours opening hidraw nodes; `/dev/uhid`'s grant; the stand-in's seat access, by its `HID_PHYS` (`72-cabinetos-wii-remote.rules`); `HID_NAME` in a node's uevent; SDL's Wii driver switched off by its hint (`startup.cpp`) | `log:` and `tv:` (Controllers) |
| A Remote with Nintendo's own id counting once (#549, "A Nintendo Wii Remote counts once, not as a pad and a Remote") | The kernel's Wii Remote driver, hid-wiimote, taking exactly Nintendo's two ids over Bluetooth (057E:0306 and 0330, kept for it in hid-quirks.c), and udev's `ID_INPUT_JOYSTICK` and `LIBINPUT_IGNORE_DEVICE` on its devices, which `system_files/usr/lib/udev/rules.d/72-cabinetos-wii-remote.rules` sets to hide them | `log:` (Kernel and startup): the driver takes exactly those two ids; `series:` Controllers lists its changes on a new kernel series. Not checked: a Remote with Nintendo's id itself, which the A9 does not have (its Remotes are TechKens) |
| Pairing pads and Wii Remotes | bluetoothctl's text (`bluetooth.cpp`, `wiiremote.cpp`); BlueZ wanting an agent for "just works" pairing (`btagent.h`) and its wiimote plugin offering the Wii's PIN (`wiipair.cpp`); btmgmt's `dev_found` and `name` lines (`cabinetos-wii-search`) | `log:` (Controllers): bluetoothctl's lines, btmgmt there; `tv:` a pad, a Wii Remote. Not checked: btmgmt's lines and the agent, seen when a pad is paired |
| Which pad is which, its battery and rumble | SDL's serials, paths and GUIDs (the shortcut button is kept per GUID, `shortcuts.cpp`), `SDL_GetGamepadPowerInfo`, a made-up joystick id on pushed events (`wiiremote.cpp`); the kernel's power_supply and input files (`battery.cpp`, `players.cpp`); a USB device's `product` and `descriptors` in sysfs, found up the tree from a pad's input or hidraw device, and in `descriptors` the XInput subtype at byte 4 of the vendor descriptor (type 0x21) right after an Xbox 360 interface (ff/5d/01), which tell a guitar (`guitar.cpp`) | `--guitar-test` reads Microsoft's layout of the descriptors and a sysfs tree laid out as the kernel's; `tv:` A Bluetooth pad (Controllers, Libraries the console's screens use), Rumble. Not checked: the battery row, a kept shortcut button |
| Network settings and first run | nmcli's terse fields and its English error words, "secrets" for a wrong password among them (`net.cpp`, `wifi.cpp`); pkcheck's answer (`probes.cpp`) | `log:` (Network): the fields. Not checked: the error words |
| Remote Play's ports and the report's link | The default firewall zone leaving 1025 to 65535 open (`report.cpp` takes a port the system picks) | `log:` (Network) |
| Wi-Fi scans only on a weak signal | NetworkManager's two background scan rules, `simple:30:-65:300` and `simple:30:-70:86400`, which it does not document and has no setting for, replaced by their text after each connect (`system_files/usr/lib/NetworkManager/dispatcher.d/50-cabinetos-wifi-scans`); NetworkManager using wpa_supplicant and never sending the rule again during a connection; wpa_supplicant 2.11 taking a new rule over D-Bus while connected, with no reconnect | The image build stops if NetworkManager's rules, its Wi-Fi backend or wpa_supplicant's version change, or the script cannot run (`build_files/wifi-scan-rule.sh`); `log:` (Network): the script's rule is the last one set this boot |
| Wi-Fi power saving off | NetworkManager's `wifi.powersave` default in `[connection]` (`system_files/usr/lib/NetworkManager/conf.d/50-cabinetos-wifi.conf`) | The image build stops if NetworkManager does not read it (`build_files/wifi-scan-rule.sh`); `log:` (Network): the card says power saving is off |
| Tailscale, for Remote Play and RomM away from home | `tailscale status --json`'s fields and state words, `tailscale up` refusing unless every setting is named (`tailscale.cpp`, `tailscaleflow.cpp`), `tailscale set`'s flags (`system_files/usr/lib/systemd/system/tailscaled.service.d/50-cabinetos.conf`) | `log:` and `tv:` (Tailscale, for Remote Play and RomM away from home). Not checked: `up`'s rule |
| Every root job | Our polkit rules, reading polkit's subject and action fields (`system_files/usr/share/polkit-1/rules.d/`) | `log:` and `tv:` (What the console may do as root) |
| System update | `bootc status --json`, the text of `bootc upgrade --check` and its progress lines, skopeo and jq, `skopeo inspect --config` giving the image's labels under `.config.Labels`, ostree's names for the layers it holds (`cabinetos-update`); RomM's heartbeat giving its version as numbers and dots, a release's tag after a "-", or "development" for a RomM built from source (`SYSTEM.VERSION`, `romm_pairing.cpp`, read by `update.cpp`); `/proc/cmdline`'s `ostree=`, the deployment's `.origin`, `/usr/share/ublue-os/image-info.json`, which no package owns (`update.cpp`) | `log:` and `tv:` (System update) |
| A new console's account and update source | systemd-sysusers and `cabinetos-update-source.service`'s `ConditionNeedsUpdate=/etc` holding at the first start of each deployment because ostree leaves `/etc/.updated` out of every new one; `bootc switch --mutate-in-place`, a flag bootc hides, rewriting the newest deployment's `.origin` and needing `/sysroot`, read-only on a running console, remounted read-write in a mount namespace of its own; the installer's own `%post` (bootc-image-builder's `osbuild-base.ks`) pointing a new console at the ISO's tag, unsigned; `bazzite-hardware-setup.service` making a second deployment, with the first one's `.origin`, on a new console's first start, after this step (`cabinetos-update-source`) | `log:` (System update): a console that updated was left as it was. Not checked: a new console's first start, which shows only by installing an ISO in the VM (`tools/installer-vm.sh`) |
| Games drives | udisks's object paths (the console works out its own disk's, `udisks.cpp`), its properties, Format's `take-ownership` and `mkfs-args`, "busy" in its errors, mounts under `/run/media/<user>` (`drives.cpp`) | `log:` (Games drives): the A9's drive is mounted. Not checked: Format, Eject, the path naming |
| A portable install hiding the PC's own drives | udev's `UDISKS_IGNORE` becoming udisks's `HintIgnore`, and Steam's Storage page leaving out a drive with it; `lsblk`'s `PKNAME`, `--inverse` and `TYPE`, and sysfs's `removable` (`cabinetos-system-disk`) | Not checked: seen only on a portable with a second drive (`tools/installer-vm.sh portable`) |
| A portable install filling its drive | sfdisk growing the last partition to the drive's end and moving the GPT's backup there as it writes, `partx --update` resizing a partition in use, the filesystems' online resize (`cabinetos-grow-root`) | The image build asserts the tools. Not checked: seen as a portable's drive staying at the image's size, said by `cabinetos-grow-root` in the journal. `ci/check-portable-boots.sh` fails the disk build if it did not grow |
| The portable disk image | bootc-image-builder's raw layout (BIOS boot, vfat EFI, ext4 `/boot`, btrfs root last) and its boot line's `console=tty0 console=ttyS0`; shim on a drive's fallback path running `EFI/BOOT/fb*.efi` when it is there and otherwise `grub*.efi` beside it; Fedora's grub finding its `grub.cfg` in `EFI/fedora` when started from `EFI/BOOT`; bootupd's `grub.cfg` reading `custom.cfg`, grub's `fallback` when the kernel is refused, and shim's `EFI/fedora/mmx64.efi`; the kernel being signed with `/etc/pki/akmods/certs/akmods-ublue.der`; Bazzite's hardware setup adding only `bluetooth.disable_ertm=1` on a normal PC, and skipping its slow job and restart when that is already on the boot line; `bootc switch` writing an `ostree-image-signed:` line in the deployment's `.origin`; the emulators' two units enabled in `/etc`, and `flatpak-add-fedora-repos.service` being what adds Flathub; btrfs shrinking while mounted; sfdisk rewriting a table from its own dump, ids kept (`ci/make-portable-image.sh`). systemd reading a unit from QEMU's SMBIOS table (`ci/check-portable-boots.sh`). bootupd rewrites the boot files it tracks when a new shim or grub arrives, so a later shim brings the fallback back on a drive already written | The script stops the disk build when the layout, the boot line or the boot files change, or the key no longer verifies the kernel; the boot check fails the build if the file does not reach first run with Secure Boot on and off, or the firmware gained an entry. Not checked: real firmware, BitLocker and a real stick, which are a person's test |
| The PC's clock on a portable install, and first run's time zone | The kernel writing the hardware clock in local time only when the first time zone it is told at a start is not UTC; chrony's `rtcsync` and its unit's name (`chronyd.service.d/50-cabinetos.conf`); the kernel's `/sys/class/rtc/rtc0/since_epoch` giving the clock's face as if it were UTC, and `timedatectl set-timezone` writing the hardware clock at once, which `cabinetos-timezone` avoids; systemd's first-boot wizard (`systemd-firstboot.service`, on in the base) skipping a disk image's first start because its `/etc/machine-id` is empty, not "uninitialized": the image has no language, keyboard or zone file, so it would otherwise ask for all three on the text console; tzdata's `zone.tab` and `iso3166.tab` (`timezone.cpp`) | The image build asserts the files and tools, no zone in the image and LOCAL in `/etc/adjtime`; `log:` (Kernel and startup): chrony's `rtcsync` and condition, the zone list. Not checked: the wizard, seen as a disk image's first start stopping at a text prompt, and the kernel's rule, seen as Windows showing a time hours off after a portable's first session |
| Game manuals | pdfinfo's "Page N size" and "rot" lines and pdftoppm's PPM (`manual.cpp`) | `log:` (Game manuals) |
| The type ramp | The font files' names (`startup.cpp`) | `log:` and `tv:` (Libraries the console's screens use) |
| Covers in every format | SDL3_image loading its codecs when first needed (`imagecodec.cpp`) | The image build asserts their sonames (`build_files/require-frontend-libs.sh`); `tv:` Home's covers |
| Downloads | libcurl refusing a raw space in an address, its error codes read as "server away" (`romm_http.cpp`) | `tv:` A download |
| Original Xbox and Switch | Flatpak's system layout, checked to say an emulator is installed (`standalone.cpp`); `flatpak run`'s flags; the program three processes down its sandbox (`proc.cpp`) | `log:` and `tv:` (Original Xbox and Switch games) |
| Windows Arcade's layers and its Windows setup | fuse-overlayfs's mount with `lowerdir`, `upperdir` and `workdir`, and its mark for a folder the game made over one of its own, an empty `.wh..wh..opq` file; bubblewrap's `--overlay-src` and `--overlay` in its user namespace, with `--unshare-pid` and `--proc`, and the work folder it leaves at mode 000; gamescope's `--backend headless` for the setup's installers; `tar` for the library owner's file (`standalone_windows.cpp`) | Not checked: fuse-overlayfs and `tar` are in no area of `ci/base-watch.txt`; bubblewrap is in Original Xbox and Switch games, whose checks start no Windows game; `ci/check-gamescope-flags.sh` reads only the session's flags. A change shows as "Couldn't start this game" or "Couldn't set up Windows" |
| No emulator reaching the network (#557) | The C library's loader letting the program's own `socket`, name lookups and `pthread_create` answer every library's call (exported by `frontend/Makefile`, `netblock.cpp`); libcurl looking a name up on a thread it starts inside the call that asked (its threaded resolver), which only the thread's mark refuses; systemd-resolved answering a lookup only through its folder `/run/systemd/resolve`, which bwrap hides (`standalone.cpp`) | `--netblock-test` in CI, on the builder's Fedora libcurl; `log:` (Downloads from RomM) runs it on the reference console with the image's; `log:` (Kernel and startup, Original Xbox and Switch games): a name lookup under bwrap fails |
| One shader cache per emulator | Mesa making `mesa_shader_cache` inside `MESA_SHADER_CACHE_DIR` (`standalone.cpp`, `standalone_xemu.cpp`) | Not checked: every game would compile its shaders again |
| The power button | logind's inhibitor, and the power key reaching SDL through gamescope (`input.cpp`, `power.cpp`) | Not checked |
| The desktop kept out, the builders in step | The packages the strip scripts remove; the builders' Fedora | `ci/check-base-update.sh`, in the pull request itself; `log:` (Apps CabinetOS removes) |
| The Steam tile | The `steam` package and Steam's session file | `log:` and `tv:` (Steam) |
| The diagnostic report | The text of many tools (`journalctl`, `nmcli`, `bluetoothctl`, `wpctl`, `tailscale`, `vulkaninfo`, `edid-decode`, `flatpak` and others) read by `system_files/usr/libexec/cabinetos-report`; and the frontend's own lines that mark a game's start and its return to Home, which its game section cuts at, and those saying a game's snapshot did not reach RomM or did, which its Saves section counts the failed tries from | The build asserts the tools are there (`build_files/build.sh`); their text is not checked. A change shows as a missing part of the next report |
| A light gun kept from gamescope and SDL (#575) | libinput honouring `LIBINPUT_IGNORE_DEVICE`, and udev's `ATTRS{product}` and `ID_INPUT_JOYSTICK`, which `system_files/usr/lib/udev/rules.d/72-cabinetos-light-gun.rules` sets on a gun's devices by its USB product string; the kernel's `EVIOCGRAB`, which holds a gun's node from gamescope's libinput while the console reads it (`lightgun.cpp`) | `ci/base-watch.txt`, Controllers: a `log:` line that a plugged-in gun's devices carry the property, and a `tv:` line |
| The virtual light guns given to emulators (#575) | uinput's absolute pointer with a phys of its own (`UI_SET_PHYS`); udev matching each by its ids, 1209 with cab2 and cab3, and setting `LIBINPUT_IGNORE_DEVICE`, `ID_INPUT_GUN`, an `ID_PATH` and the seat's tag, which systemd's seat rules turn into the console's access (`72-cabinetos-light-gun.rules`, `vgun.cpp`); udev's own input_id marking one an `ID_INPUT_MOUSE`, an absolute pointer with mouse buttons and no `BTN_0`, `BTN_TOUCH` or pad button, by which RPCS3's Move takes it (`vgun.cpp`'s RPCS3 layout) | `--virtual-gun-test` on a console, from `ci/base-watch.txt`: the devices' name, place, ids and shape in both layouts, udev's mouse mark on the RPCS3 ones, and, where the rule gave access, what is written into them read back; not in CI, which has no `/dev/uinput`. `udevadm verify` reads the rule file |

### Moved by a pin of ours

| What | Leans on | Checked when the pin moves |
|---|---|---|
| Which home games take a light gun (#575) | Batocera's `resources/gamesdb.xml` (a game's `<gun>` and its id, a title in lower-case letters and digits), libretro-database's No-Intro and Redump DATs (each release's name, its serials, the size and CRC of the one track a disc's DAT lists) and MAME's `hash/nes.xml` (an NES cartridge's PRG and CHR), each at the commit `tools/light-gun-games.py` pins; the product code where each disc keeps it (SYSTEM.CNF and IP.BIN, read by Sigil; a Saturn's header at 0x20 and a Sega CD's at 0x180; a PS3 package's content ID at 0x30; a PlayStation EBOOT's PARAM.SFO), a CHD's track list, CloneCD's `.ccd` and cdrdao's `.toc`, UNIF's chunks, and Mode 1's EDC and libchdr's ECC for a cooked image rebuilt raw (`lightgun_games.cpp`) | The tool stops on a line of the hand-kept file it cannot apply, and prints each id no release matched and each fingerprint it left out because another game shares it; `--light-gun-test` holds the shipped list to fingerprints read off MMagTech's own copies. Not checked: a database renaming a release, which the tool's printed lines show |
| Four players through a Genesis adapter | Genesis Plus GX's 4 Way Play (`RETRO_DEVICE_SUBCLASS(JOYPAD, 3)`, 0x401) and Team Player (subclass 5, 0x601), both its 3-button kind, in `retro_set_controller_port_device`, and its numbering of the players in order through what is plugged in (`osd_input_update_internal_bitmasks`), both in `libretro/libretro.c` | that a game on `four-player-games.txt` still takes players 2 to 4 with its adapter |
| MAME 0.289's saves and high scores | libretro MAME writing NVRAM, settings and high scores only in `retro_deinit` (`retro_finish`), so the console shuts every core down as a game is left (`play.cpp`); its folders split between the save folder (cfg, diff, nvram) and the system folder (home, ini, plugins) by `opt_type` in `retro_init.cpp`; the high-score plugin writing a game's scores as `<set>.hi` to its homepath's `hiscore` (`plugins/hiscore/init.lua`), which `mamehome.cpp` points at the person's save folder; and the plugin starting only with `boot.lua` and `json` beside it. Of those folders `nvram/` and the `.hi` files go to RomM (`savetable.cpp`, `inDirectorySave`) | `cores/fetch-mame.sh` stops when the folders, the plugin's path or its scores' name, or the deinit read otherwise at the pin. Not checked: that a MAME which saved earlier would only save earlier |
| FinalBurn Neo's board memory and high scores, and its CPS3 states | FinalBurn Neo writing a board's memory as `fbneo/<set>.fs` and its EEPROM as `.nv` in the save folder (`savetable.cpp`); FinalBurn Neo reading its list, `hiscore.dat`, from `fbneo/` in the system folder as a game loads, where `launch.cpp` links the image's copy of it, and writing a game's scores as `fbneo/<set>.hi` in the save folder as it closes (`src/burn/hiscore.cpp`, `src/burner/libretro/libretro.cpp`); and its asking what a state is for (`RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT`), which `core_memory.cpp` answers, since it takes no answer as netplay: no scores kept, 8 MB left out of a CPS3 state, and the date 2018 for a game that reads one (`TweakScanFlags` in `retro_memory.cpp`, `cps3Scan`, `BurnGetLocalTime`) | The core's build stops when the memory's names, the list's folder, the scores' or the question reads otherwise, or the list is missing (`cores/build-core.sh`, its fbneo_libretro block). Not checked: what it does with the answer, seen as scores gone at the next start |
| MAME 2003-Plus's board memory and high scores | MAME 2003-Plus writing `mame2003-plus/nvram/<set>.nv` and `mame2003-plus/hi/<set>.hi` in the save folder (`savetable.cpp`) | The core's build stops when a folder or an ending reads otherwise (`cores/build-core.sh`, its mame2003_plus block) |
| melonDS's last save before quitting | A patch: `NDSCart_SRAMManager::FlushSecondaryBuffer()` added to `retro_unload_game` (`cores/build-core.sh`, the melonds block; Cabinet's) | The patch's anchor is asserted, so the build stops. No issue (it predates the rule of 2026-10-20) |
| PPSSPP's shader cache, and its CPU engine named in the log | Two patches: the cache saved in `GPU_GLES::DeviceLost`, a log line in `MIPSState::Init` (`cores/build-core.sh`, the ppsspp block; Cabinet's) | Asserted. No issue (they predate the rule) |
| Each 3DS game its own folders | A patch to Azahar's `SetUserPath` | Asserted; tracked on #534 ("Azahar patch: each game sets its own folders (until Azahar fixes SetUserPath)") |
| PS2's sound through the console | A patch to PCSX2's `pcsx2/Host/AudioStream.cpp`, and `AudioStream`'s own members (`frontend/ps2/CabinetPS2Audio.cpp`) | The anchor is asserted (`cores/build-pcsx2.sh`); a changed member fails the build. Not an upstream fault, so no issue |
| A game set as a slave cabinet, linked to itself (Dirt Devils) | A patch to Supermodel's `Src/Model3/SimNetBoard.cpp`: a machine linked to itself takes the master's path whatever its game is set to (`cores/build-supermodel.sh`, "the patch") | Asserted. Not a wait: Supermodel declined it (trzy/Supermodel#360), so it stays, and its issue, #634 ("Supermodel patch: a machine linked to itself runs as the only cabinet (Dirt Devils)"), is closed (`docs/decisions/2026-11-01-declined-patch-gets-no-issue.md`) |
| The PS2 host (`frontend/ps2/`) | PCSX2's internals, not a library interface: 55 `Host::` functions, `EmuFolders`, `VMManager`'s start order, `PadDualshock2`'s and `PadGuitar`'s inputs, PadGuitar taking its whammy as 127 less 255 times the value (so the host hands it half), the guitar's type name for a port's `Type` key and PCSX2 making a new pad when that changes (`LoadConfig` in `pcsx2/SIO/Pad/Pad.cpp`), the multitaps' `[Pad] MultitapPort1` and `MultitapPort2` keys and the numbers of their controller slots (`sioConvertPortAndSlotToPad` in `pcsx2/SIO/Sio.cpp`), the settings keys it fills in memory (PCSX2 ignores unknown ones), the patch named "Widescreen 16:9", `GSSaveSnapshotToMemory`, the memory map RetroAchievements reads, and a linker wrap of `InputManager::SetPadVibrationIntensity` by its mangled name | A missing function fails the build (`-z defs`, the probe in `cores/build-pcsx2.sh`). The picture keys: `tools/check-applied.sh` reads the `[ps2] renderer` line. Not checked: the other keys, the rumble wrap (it links and does nothing), the memory map, a guitar's port (PCSX2 logs `Pad: Guitar Config Finished` for it, or `DS2 Config Finished`) |
| A light gun in PlayStation 2's GunCon 2 games (#575) | PCSX2's GunCon 2 (`pcsx2/USB/usb-lightgun/guncon2.cpp`): its type name `guncon2` in a port's `USB1`/`USB2` section, a port taking an aim of its own once any of its four `Relative*` keys exists, its inputs by their names (`Trigger`, `ShootOffscreen`, `Recalibrate`, `A`, `B`, `Start`, the D-pad, the four `Relative*` half axes) through `USB::SetDeviceBindValue`, its table of games by disc code (`s_game_config`), its calibration shot reporting 0,0 a moment after it fires; `GSTranslateWindowToDisplayCoordinates` and the window size in `ImGuiManager`, from which `CabinetPS2Gun.cpp` finds where PCSX2 drew its picture, a surfaceless window keeping the size it is given; `USB::CheckForConfigChanges` making a port's device when its type changes mid-game (`VMManager::ApplySettings`); gamescope never letting a game's window be smaller than the screen, nor PCSX2's pictures through its Vulkan layer (2026-11-28, gamescope 3.17), which is why a game started with a gun is drawn by the console | The table: `frontend/ps2/compile.sh` stops the build when it is gone or under 20 rows. An input name gone is said in the log (`[ps2] PCSX2's GunCon 2 has no input named`). Not checked: the rest. PCSX2 logs `(GunCon2) Using automatic config for '<code>'` when a game first talks to its gun |
| PS2's widescreen patches | `PCSX2/pcsx2_patches` at a pinned commit, packed as PCSX2 does | `cores/build-pcsx2.sh` asserts the commit and that `patches.zip` was made |
| The save's picture of a game narrower than the screen, cut to the game (#346) | PCSX2 in its own window and every emulator run as a program drawing such a game in the middle of the screen with black (0) down both sides, in the picture of the game's plane `gamescopectl screenshot` takes (`savepicture.cpp`, `cutBars`). Read at 4K from PCSX2 and xemu on 2026-11-21 | Not checked. A change shows as save pictures on RomM with black bars down their sides again, the console's log saying `kept whole` |
| Every option the console sets on a libretro core | The option names and values each core declares | `--check-option-tables` in CI, and `cores/check-options.sh` at each core build (`cores/options/`); Dolphin's and FBNeo's lists by hand (`tools/check-applied.sh --lists`). Not checked: the defaults the console leaves alone and relies on (`coreoptions.cpp`) |
| How each core is driven | Behaviours of single cores the host works around: Flycast's four ports and threaded renderer, PPSSPP's Vulkan 1.0 request and its abort at a raised log level, Dolphin's mid-game geometry and its memory map from the first frame, melonDS's GL context, Azahar's states, Mupen64Plus-Next's frame per state, the queue lock argued from each Vulkan core's source (`core*.cpp`, `vkhost.cpp`, `pace.cpp`) | Not checked: seen only in a game on that core |
| A fight stick's layout in arcade games | The order each arcade core declares a game's buttons in: FBNeo in the game's own order, Flycast a Naomi or Atomiswave board's in the board's (B A Y X R L R2 L2, its `nao_joymap` and `aw_joymap`), MAME 2003-Plus in RetroPad id order with its Classic table (`EMIT_RETROPAD_CLASSIC` in `src/mame2003/mame2003.c`) saying which id is which button, copied into `fightstick.cpp`; MAME 0.289 naming none, so the console declares them from its catalogue's count in its joypad's order, B A Y X L R then L3 and R3 (`button_mapping` and `configure` in `src/osd/modules/input/input_retro.cpp`, `fightstick.cpp`'s `kMame`); sm2-emu hearing no RetroPad at all, so the console lays out the three buttons its list gives a game (`buttons3` in `data/games.xml`) and writes the pad button each landed on into its settings (`pad<n>_button_button<k>`, `standalone_sm2emu.cpp`); Supermodel likewise, its four for a fighting game or Spikeout and three for Virtua Striker (`standalone_supermodel.cpp`, from its catalogue); and FBNeo's own combination buttons, known only by their names, "Buttons AB" and the like (`src/burner/libretro/retro_input.cpp`) | MAME 2003-Plus: the core's build stops when the table, or the plain joypad that selects it, reads otherwise (`cores/build-core.sh`, its mame2003_plus block); and a `[fightstick]` line in the log when a label's own button number ("Button 3", "B3: ...") is not the table's. FBNeo: its build stops when a combination button is named otherwise, the "P1 " is no longer taken off a name, or a game's own button is named "Buttons ..." (its fbneo_libretro block). Flycast: its build stops when either map reads otherwise (its flycast block). MAME 0.289: `cores/fetch-mame.sh` stops when its joypad's order or its 7th and 8th move. Not checked: FBNeo's order, seen only as a stick's buttons in the wrong places; the count in MAME's list, seen as too few or too many rows in Controls |
| Holding Start opens a MAME's own menu, or a Naomi or Atomiswave board's test menu | MAME 2003-Plus opening its menu on Tab or on player 1's ninth button (`IPT_UI_CONFIGURE` in `src/inptport.c`), the left stick click being the ninth button in all four of its layouts (`EMIT_RETROPAD_*` in `src/mame2003/mame2003.c`), and its reading the keyboard on port 0 beside the pad while `mame2003-plus_input_interface` is at its default, "simultaneous" (`osd_is_key_pressed`); the console presses Tab and keeps the click from it (`arcadesettings.cpp`). MAME 0.289 opening its menu on Tab alone, with no button for it, and hearing keys only through its keyboard callback (`retro_keyboard_event`, set with `RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK` in `src/osd/libretro/libretro-internal/libretro.cpp`), which `Core::setKey` tells. FinalBurn Neo's own hold, its `fbneo-diagnostic-input` left at "Hold Start", which reads port 1's pad whatever the port holds (`PollDiagInput` in `src/burner/libretro/retro_input.cpp`), so player 1's light gun's Start is sent there too (#575). Flycast's board Test and Service on L3 and R3, which the console keeps from every player and presses Test with | MAME 2003-Plus: the core's build stops when the menu's keys, the click's button or the option's default read otherwise (`cores/build-core.sh`, its mame2003_plus block). Flycast: its build stops when L3 and R3 are no longer Test and Service (its flycast block). MAME 0.289: `cores/fetch-mame.sh` stops when Tab is no longer its key, a button opens its menu, or it no longer gives a keyboard callback. Not checked: FinalBurn Neo's default, seen as a hold that opens nothing |
| A DS or 3DS game's screens on L3, the DS's lid on R2 | melonDS's lid on L3 and its swap on R2 (`src/libretro/input.cpp`), and its `melonds_screen_layout` read again mid-game, the new shape sent; Azahar's Home and swap on L3 (`src/citra_libretro/citra_libretro.cpp`), its `citra_layout_option` and `citra_swap_screen` read again mid-game (`HasUpdatedConfig`), and its HOME doing nothing until the 3DS Home Menu has run (`AppletManager::ButtonUpdateEvent`); the console keeps L3 from both and gives melonDS R2 as its L3 (`screenview.cpp`) | The option values: `--check-option-tables`. Not checked: the buttons and the options read mid-game; a pin that moves them shows as L3 changing nothing, or closing the DS lid |
| Controls' rows and a person's changes | Each arcade core's names for a game's buttons, as it declares them: the rows are its words, MAME 2003-Plus's "B<n>: " taken off (`controls.cpp`, `trimLabel`), MAME 0.289's, sm2-emu's and Supermodel's the console's own "Button 1" on (`fightstick::mameButtons`, `fightstick::programButtons`), and a person's file names each moved button by those words | Not checked: a name a new pin changes leaves that person's line for it unused, said once as `[controls] <game>: no button called ...`, and the button back where it was; a changed prefix shows on the row |
| A Naomi or Atomiswave game's save, and its BIOS | Flycast writing a board's files as `reicast/<the zip's own name>` in the save folder with `.nvmem`, Atomiswave's `.nvmem2`, `.eeprom`, `.card` or `-p<player>.card` after it, and reading a board's BIOS zip from `bios/dc/` by the names in its `naomi_roms.cpp` (`savetable.cpp`, `launch_routes.cpp`) | The core's build stops when the folder or one of the names reads otherwise (`cores/build-core.sh`, its flycast block); the BIOS names come from its own list (`cores/arcade-sets.sh`) |
| Neo Geo as the arcade board | FinalBurn Neo's `fbneo-neogeo-mode` and its value `MVS_EUR` (`coreoptions.cpp`), an option it declares only with a Neo Geo game loaded | `--check-option-tables`, against FBNeo's list taken on a Neo Geo game (`tools/check-applied.sh`) |
| Which emulator plays an arcade game | Each emulator's own list, read in CI at the pin: FBNeo's "Arcade only" DAT and its drivers (the BIOS files they mark `BRF_OPT`, the only ones its loader does without; input lists named "P1 Gun X" for its light-gun games, "P1 Kan", "P1 Pon" or "P1 Chi" for a mahjong panel, and the `GBF_CASINO` genre), 2003-Plus's `metadata/mame2003-plus.xml` (its default `biosset`, the BIOS it loads) and the categories of its `metadata/catver.ini` for the games made for anything but a controller, MAME 0.289's `-listxml` (mamedev's release asset; its default `biosset`, its devices' files, which it lists under each device, `ismechanical`, its mahjong, hanafuda and gambling controls, its light guns, and a touchscreen device beside a light gun, with its player 1's button count), the form of Flycast's `naomi_roms.cpp` and `naomi_roms_input.h` (a reload or Atomiswave trigger for a gun game, no player buttons for a game played on its screen), and sm2-emu's `data/games.xml` (its `preliminary` flag and `<lightgun>`, a clone taking its parent's regions it names none of and its flags, as its `src/rom/game_db.cpp` does, a region marked `required="false"` left out, `buttons3` for a three-button game), and Supermodel's `Config/Games.xml` (a clone's files laid over its parent's by offset as its `src/GameLoader.cpp` does, a region marked `required="false"` left out, its input types for the button count) with MAME 0.289's light-gun and not-for-a-controller marks for the same set, its own list giving the mounted guns and the light gun the same control; and for Chihiro, MAME 0.289's `-listxml` for the sets and their parents, the fork's `chihiro_game_names` in `hw/xbox/chihiro/chihiro.c` for each parent's ID and save name, and its JVS profiles in `config_spec.yml` (`chihiro.jvs.profile`; one with a `trigger` is a light-gun game), each placed on its sets by `cores/arcade-sets.sh`'s `PROFILE_SETS`; a converted Chihiro image's boot.id, `BTID` with `XBAM` 0x20 in and the ID at 0x30 on a 512-byte step of a FATX image (`arcadematch.cpp`, `chihiroId`); and for Lindbergh, Linux Loader's own source at its pin: its program names in their order (`games[]` in `mainShared.c`), its table of game versions (`gameData.c`) by the fingerprints `config.h` defines, each with its kind (driving, flying and digital on a controller, shooting a light gun, mahjong a panel) and whether it works, each placed on its program by `cores/arcade-sets.sh`'s `PROGRAM_GAMES` and checked against the loader's list of original programs, and the fingerprint as `mainL.c` takes it (CRC32 of 0x4000 bytes from 10 into the third program header's segment, when that is a loaded, readable and executable one); and for Windows Arcade, windowsarcadeloader's own tree at its pin: one line per profile in `systemprofiles/`, over its `defaults.yaml`; works by the status column of its `IMPLEMENTATION.md` status table ("works" or a player's report, "user", first; a game with a profile and no row does not); the marks from `input.touch`, `input.mouse_wrap`, the words of the name and the opening comment, and for `input.guns_enabled` the status row's gun count and the comments' touch or gun; the Windows setup and the verbs `prepare` installs (`main.rs`), each picture option the profile declares under `options:` (a key ending `RESOLUTION` or `RENDER_SCALE`) with the default its env gives, whether it sets any of a pad's eight buttons (`a b x y l1 r1 l2 r2`) under `input.gamepad`, the loader merging those keys one by one over `defaults.yaml`'s, and the runner its `defaults.yaml` names; RomM's `teknoparrot` platform, a folder of that name or one mapped to it, for the Windows arcade games (`arcadematch.cpp`, `isWindowsSlug`); RomM's `archive_members` for a loose zip and its listing of a folder game's top-level files, of every file of a Lindbergh folder (`lindberghprograms.cpp`), and of every file of a Windows Arcade folder and a zip's or 7z's members there, for the game's `.windowsloader` file; that file's name, without its `.windowsloader` ending and as it is spelt, as windowsarcadeloader's game id (`arcadematch.cpp`, `windowsGameId`); a CHD's header layout, versions 3 to 5, for its SHA1 (`arcadematch.cpp`) | `cores/arcade-sets.sh` stops on a list it cannot read, one that comes out short, or a line out of form, for Chihiro on a profile or a set its table does not place, for Lindbergh on a program or a game version its table does not place, a program whose games are of two kinds, or a fingerprint `mainL.c` no longer takes that way, and for Windows Arcade on a profile key in a form its reader does not take, a status in a form it does not know, a game id twice, a prefix or verb it cannot read, a picture option's default that is not one of its values, an `input.gamepad` entry in a form its reader does not take, or a `defaults.yaml` that no longer lays a pad's eight buttons out as `vpad.cpp` turns them from. Not checked: RomM's fields, and its labels for arcade folders (`arcadematch::isArcadeSlug`), read against a RomM update by hand |
| Where each core keeps saves and firmware | File names and folders each core writes and reads: Flycast's VMU, the Sega CD `.brm`, 3DO's nvram, PPSSPP's `SAVEDATA`, Azahar's `sdmc`, the BIOS names (`savetable.cpp`, `filesave.cpp`) | Not checked: a moved file means saves stop travelling, with no error |
| States with achievement progress | RetroArch's state file layout, version 1 (`statefile.cpp`) | Not checked; a state of another version is refused and logged |
| GameCube and Wii saves, rumble, Miis | Dolphin's `Dolphin.ini` (`SlotA = 8`, a raw value of Dolphin's device list), its save and NAND folders, SYSCONF's `BT.MOT`, the Mii file, its device ids as raw numbers (`dolphinprep.cpp`, `savetable.cpp`, `wii.cpp`, `wiimii.cpp`, `core.cpp`) | Not checked |
| The Wii bridge's stand-in Remote | Dolphin and Cemu finding a Remote by Nintendo's id on hidraw, and Dolphin's extension encryption (`wiibridge/`) | `tv:` A Wii Remote (Controllers), when BlueZ moves. Not checked when Dolphin's or Cemu's pin moves |
| Every emulator run as a program | A Flatpak's process name, found in `/proc` (`eden`, `xemu`; one in the image, sm2-emu, Supermodel, xemu-chihiro and Linux Loader among them, is bwrap's one child, whatever it calls itself; windowsarcadeloader's is found by its name, `arcade-launcher`, in its own process space); exit status 0 read as the player quitting, but for windowsarcadeloader, whose games never quit (`neverQuits`); its log's wording; its window title (Eden's and Xenia's change only while a game runs, `xtitles.cpp` reads them through Xwayland); its honouring of `XDG_*` folders (`standalone.cpp`) | Not checked: a missed match leaves the player on the emulator's own box until the pause menu |
| The virtual pads given to emulators | SDL's GUID layout and button numbering, as each emulator's own SDL computes them, for the plain controllers and for the stand-in DualSense, whose buttons the kernel's driver numbers (`vpad.cpp`, `vdualsense.cpp`) | Not checked: buttons scrambled with no error |
| Switch (Eden, Flathub pin) | Its flags `-f -g`, portable `user/` folder, `qt-config.ini` keys and their `\default` siblings, `Controls` strings, among them `motionleft` and `motionright` bound to the stand-in DualSense by its GUID with `motion:0` (#669), `profiles.dat` layout and the save folder named from it, with the device's all-zero one beside it, keys and firmware folders, log phrases and loader error numbers, window title (`standalone_eden.cpp`, `standalone.cpp`, `quality.cpp`) | `tools/check-applied.sh` reads the picture keys from Eden's log. The rest is not checked: a renamed key is a box over the game, a changed `profiles.dat` stops Switch saves travelling with no error |
| PS3 (RPCS3, our pin) | Its flags, the log lines that say an install worked, `config.yml`, `CurrentSettings.ini`, `Default.yml` (evdev names, and each player's `Buddy Device`, `Motion Sensor`, `Device Class Type`, `Vendor ID` and `Product ID` keys) and `vfs.yml` keys; its two guitars, RedOctane's Guitar Hero guitar 0x12BA:0x0100 and Harmonix's Rock Band guitar 0x12BA:0x0200, class 1, in its product list (`Input/product_info.cpp`), which a player's ids must match for the game to see a guitar, and Warriors of Rock's tilt working only with the Rock Band one (RPCS3 issue 9149), which is why every PS3 game but two gets it (`standalone_rpcs3.cpp`, `guitar.cpp`); a guitar's motion device read as a Guitar Hero guitar's accelerometer, 0x200 level and 0x180 with the neck up (`vpad.cpp`); its evdev handler finding a player's motion device by its name and the accelerometer property, and reading its axes, 0 to 1023, as the DualShock 3's units, 512 at rest and 113 a g (`standalone_rpcs3.cpp`, `vpad.cpp`); the installed layout, `.rap` and an unlock key's `.edat` in `exdata`, and a package's kind in its clear header, 11 for a key (`standalone_rpcs3.cpp`); its per-game settings database as a file, `GuiConfigs/config_database.dat`, the JSON its `read_json` requires of it, and its log lines `Finished reading config database from file` and `Applying database config` (`standalone_rpcs3.cpp`, `build_files/rpcs3-config-database.json`); its Move as a gun (#575): the `Input/Output:` keys `Move: Gun`, `Camera: Fake`, `Camera type: PS Eye` and `Show move cursor`, its evdev gun reader taking, once in each of a game's programs, the first eight input nodes udev marks `ID_INPUT_MOUSE` in udev's order, event, mouse and joystick nodes alike, and of those, by their nodes' names, each it can open with absolute X and Y and a key (`Emu/Io/evdev_gun_handler.cpp`), which is why every input node marked a mouse but the virtual guns' event nodes has an empty udev entry in its world (`standalone_rpcs3.cpp`), and each Move's buttons on fixed codes, BTN_LEFT T to BTN_6 Square (`gun_input_to_pad` in `cellGem.cpp`, `vgun.cpp`) | `build_files/install-rpcs3.sh` asserts it starts and is the pinned build, that the snapshot is the JSON RPCS3 reads, and that the program's text still holds the file's name, both log lines, and the Buddy Device and four Motion Sensor keys; `tools/check-applied.sh` reads the `Video:` lines and that the database was read. The rest is not checked: a handler that stops matching the motion device logs `add_motion_device in bindPadToDevice failed` and every pad lies still, and changed units show as a tilt too strong, too weak or the wrong way; a guitar's three keys, which RPCS3 logs as each pad's `VID`, `PID` and `class_type` (0x12ba, 0x100 or 0x200, 0x1); the Move as a gun, which shows as no gun, or the guns the wrong players', in a PS3 gun game, and which RPCS3 logs as `Lightgun: Adding device N` for each gun it takes, only once a game asks for a Move |
| Original Xbox (xemu, Flathub pin) | Its flags, `xemu.toml` keys, QMP's `memsave` and the XBE header to see the running title, its menu's buttons, and its blank drive's qcow2 and FATX layout (`standalone_xemu.cpp`, `xboxhdd.cpp`) | `tools/check-applied.sh` reads `renderer` and `surface_scale`; the drive's headers are checked as it is read; the drive file is pinned by checksum (`build_files/install-xemu-drive.sh`). The rest is not checked |
| Xbox 360 (Xenia Edge, our pin) | About 27 `--` settings (an unknown one makes it print its help and quit, `tools/check-applied.sh`'s header), the `x> ` log prefix, its title, the profile's `Account` file and its encryption (`standalone_xenia.cpp`, `x360profile.cpp`) | `tools/check-applied.sh` sees that a log was written. The rest is not checked |
| Wii U (Cemu, our pin) | `-g -f`, log phrases and its "Error" box, `settings.xml` and controller profile keys, among them `motion`, which turns a stand-in DualSense's tilt on, and its reading that tilt for the GamePad alone (`VPADController::update_motion`, #669); its turning SDL's PlayStation HID driver on in code (`SDLControllerProvider.cpp`), which `SDL_JOYSTICK_HIDAPI_PS5=0` in its environment overrides so the stand-in is read through its event node, the save folder, the GPU's UUID (`standalone_cemu.cpp`); the `.wua` archive layout (`wiiu.cpp`) | `tools/check-applied.sh` reads `api`, `VSync` and `AsyncCompile`. The rest is not checked: a renamed `motion` key leaves the GamePad lying still, and a renamed hint leaves the game with no controller at all |
| Model 2 (sm2-emu, our pin) | Its flags `--config`, `--nvram` and `--game`, the `sm2-emu.ini` keys the console writes (its shortcuts, Guide chords and overlay off, Vulkan, the render scale, the pads, its gun mode and each gun's buttons by evdev code), its light guns found through libudev, by udev's `ID_INPUT_GUN` and ordered by `ID_PATH` (`src/osd/evdev_gun.cpp`, built in with `SM2_EVDEV`), SDL's quit on SIGTERM ending its loop and NVRAM written only after it, its `<set>.nv` and `<set>.eeprom` names, the two lines it prints for a game it cannot open, its `games.xml` found at `../share/sm2-emu` (`standalone_sm2emu.cpp`, `standalone.cpp`) | `cores/build-sm2emu.sh` stops when a flag, key or gun role the console uses is not in its source, it no longer takes a gun by `ID_INPUT_GUN` or orders them by `ID_PATH`, the quit or the NVRAM write moves, the Vulkan backend or libudev is not built in or libcurl is linked; `build_files/install-sm2emu.sh` checks its libraries against the image. Not checked: the file names and the two lines, seen as saves not travelling or "The game closed unexpectedly" in place of "Couldn't start this game" |
| Model 3 (Supermodel, our pin) | Its flag `-game-xml-file` and every `Supermodel.ini` setting and input the console writes (every key shortcut, Test and Service off, the net board linked to itself on 1970, the drive board running, its forces reaching a pad as rumble, gamepad input, two sound channels, a light gun's stick with no dead zone, `InputJoy<n><axis>DeadZone`), a mapping's sources taken in order, the first off its centre (`Src/Inputs/MultiInputSource.cpp`), its picture the board's 496:384 centred in its window (`SetGLGeometry`), its folders kept beside a `Config` in its working folder, the crosshair pictures it will not start without, SDL's quit on SIGTERM ending its loop and NVRAM written only after it, its `<set>.nv` name, the two lines it logs for a zip it cannot use, a net board linked to itself running alone (`standalone_supermodel.cpp`, `standalone.cpp`) | `cores/build-supermodel.sh` stops when a flag, setting or input the console writes is not in its source (read from `standalone_supermodel.cpp` itself, a joystick's axis setting by the way Supermodel makes its name), the quit, the NVRAM write, the working-folder rule or the self-linked net board moves, or SDL2_net is not taken from its own `lib/`; `build_files/install-supermodel.sh` checks its libraries against the image. Not checked: the file name and the two lines, seen as saves not travelling or "The game closed unexpectedly" in place of "Couldn't start this game"; the sources' order and the picture's shape, seen as a gun in The Lost World that does not aim or aims beside where it points |
| Chihiro (xemu-chihiro, our pin) | Its flags `-config_path` and `-dvd_path`, every `xemu.toml` setting the console writes (every keyboard shortcut off, its menu bar and messages off, Vulkan, the scale, the network and linked cabinets off, Export, the JVS bindings, the card slots, the BIOS and network firmware paths, a light-gun game's pointers), its input numbers (2001 plus SDL's button, 3001 plus an axis times two plus 1 for positive, read from the pad on port 1; 1001 plus a pointer's button bit, BTN_LEFT, BTN_MIDDLE and BTN_RIGHT first and BTN_1 to BTN_8 from the sixth), a pointer named by its ids before its place, player 2's gun buttons read from player 2's pointer, the board's files it finds beside `chihiro_xbox_bios.bin` under MAME's names, the network firmware's version mark, its data folder under SDL's preferred folder for "xemu", "xemu" (XDG_DATA_HOME), its saves `saves/<game>.sav` and `<game>.dimm` named by the game's ID through `chihiro_game_names`, its cards `cards/<game>[_p1\|_p2]_<date>.bin` and which slot each game reads, qemu's shutdown on SIGTERM with the save written by the board's exit notifier, its two lines for an image it cannot read or a board file it lacks, its menu on Guide and on Back with Start (`standalone_chihiro.cpp`, `standalone.cpp`, `arcadematch.cpp`) | `cores/build-xemu-chihiro.sh` stops when a setting the console writes is not in `config_spec.yml` (read from `standalone_chihiro.cpp` itself), a shortcut is left on, any of the rest above moves in the source, or the Vulkan renderer is not built; `build_files/install-xemu-chihiro.sh` checks its libraries against the image. Not checked: the two lines, seen as its own screen held until the pause menu, and the menu chords, seen as its menu over the game |
| Lindbergh (Linux Loader, our pin) | Its flags `-g`, `-c`, `-o` and `-d` and the environment it reads them back through, the game started through the shell as its child (`system`, `linuxExe.c`), every `linuxloader.ini` key the console writes (`config.c`, `applyIniConfig`; `--create`'s `EMULATE_ID_CARD_READER` is a name nothing reads, so the console writes `EMULATE_ID_CARDREADER`), the controls file's names (`ExitGame`, `Test`, `P1_Coin`, `P1_Service`, `GC0_BUTTON_GUIDE` and the rest of SDL's names after `GC<n>_BUTTON_`, a light gun's `GC<n>_AXIS_RIGHTX` with `GunX_Centering` and `GunX_DeadZone`, its picture letterboxed in the game's own shape, `blitStretching.c`, from each version's size in `gameData.c`, `[ControllerGUIDs]` with SDL's GUID, the name's checksum cleared, a shooting game's `ActionButton` as the board's push 4, `initJvsMappings`, and a controller's button bound to two actions pressing both, two at most, `addBinding`, as each player's Start is bound to Start and Action), `sdlQuit` writing the board's memory and exiting 0 after `ExitGame`, `eeprom.bin` and `sram.bin` written to `EEPROM_PATH` and `SRAM_PATH` and the cards to `ID_CARDFOLDER`, `CARDFILE_01` and `02`, what it writes into the game's folder (`fs/compiledmesa`, `tmp/`, `/var/tmp/warning` redirected), its graphics chip's maker read from OpenGL ("AMD" on the image's Mesa), and its AppImage's libraries against the image's (`standalone_lindbergh.cpp`, `standalone.cpp`, `build_files/install-linuxloader.sh`) | `build_files/install-linuxloader.sh` stops when the AppImage's checksum, its program or library, a flag, a settings key, a controls name, `sdlQuit`, the game-folder writes or the libraries the image lacks are not there, a file the console's user cannot read, or a library left unresolved against the image; `cores/arcade-sets.sh` when the child start or the GPU maker's reading moves in the source. Not checked: the quit's clean exit and the save paths, seen on the A9 at each pin move |
| Windows Arcade (windowsarcadeloader, our pin; GE-Proton11-14 and winetricks 20260125, pinned) | Its `run <game>/<gameid>.windowsloader` and `prepare <gameid>`, with `--root` and `--profile`; the `.windowsloader` file, its name the game and its first line the program; the layer order (its defaults, `<root>/launcher.yaml`, the system profile, the user profile, each `--profile` last) and its profiles' refusal of unknown keys; the profile keys the console writes in its layer (`lib64_dirs`, `input.exit_combo`, `input.exit_keys`, `input.keyboard_enabled`, `input.guns_enabled`, `input.guns_grab`, `input.guns_mouse`, `env`) and the variables it sets there (`WAL_DESKTOP_UNMANAGED`, read by every board's payload, `WAL_FREEPLAY`, the Sinden border's three and `WAL_CROSSHAIR`, the border as wide as a share of the screen's width; the guns it reads, those udev marks `ID_INPUT_GUN`, in event-node order, and each game's picture option); the pads taken in SDL's order of connection, which is the console's player order, with no `WAL_PLAYER_PADS`, and its own pad layout in `defaults.yaml` (the cabinet's top row, buttons 1 to 4, on X, Y, R1 and L1 and its bottom row, 5 to 8, on A, B, R2 and L2, which `vpad.cpp` turns a pad's buttons from in a game whose profile lays out no pad; Coin on Back, Start, the cabinet's Service and Test on the stick clicks held); the stop, SIGTERM to the launcher (ctrlc's termination), which runs `wineserver -k` and exits 0, as it does when a game ends by itself; the profiles' winetricks lists (`prefix_tricks`, `tricks`) and the setup's own record of what went in, `.wal-tricks`, which says a setup is ready; where each game writes: its own folder, its run folder `drive_c/wal/<system>/<gameid>` (`<system>` the board's payload, not the profile's folder) and Wine's user folders; the registry file's form the console reads and writes (Wine's `user.reg`: a key's `[...]` line with its backslashes doubled, a value's line starting with its quoted name or `@=`, a key named twice read as one, the later values winning); GE-Proton's own FFmpeg in `lib/x86_64-linux-gnu`, and DXVK's `dxvk.maxFrameRate` given through `DXVK_CONFIG` (its DXVK reads no `DXVK_FRAME_RATE`); winetricks' cache: `W_CACHE`, else `XDG_CACHE_HOME`'s, `w_download_to`'s cache hit with the right sha256 downloading nothing, a verb writing into the cache while it runs, the launcher's own .NET 1.1 installer under `XDG_CACHE_HOME`, and the unpackers and downloader winetricks looks for even with its cache full (`standalone_windows.cpp`, `arcadematch.cpp`) | `cores/build-windowsarcadeloader.sh` stops when the command line, the `.windowsloader` file, the layers, the profile keys and their refusal of unknown keys, `WAL_DESKTOP_UNMANAGED`, `WAL_PLAYER_PADS`, the run folder, the stop, the shared setup's verbs, the winetricks it runs or the .NET 1.1 installer's cache moves in the source; `build_files/install-windowsarcadeloader.sh` when the launcher, the payloads, the runner's Wine, FFmpeg or DXVK (`DXVK_CONFIG`, `dxvk.maxFrameRate`) or winetricks' cache and `w_download_to` no longer hold it, a verb the catalogue names is not winetricks', a command it runs (`cabextract`, `unzip`, `7z`, `curl`, `sha256sum`, `kill`) is not in the image, or a library is unresolved against the image; `cores/arcade-sets.sh` when `w_download_to` changes form or `defaults.yaml` lays a pad's eight buttons out otherwise; `checks.yml` when `cores/windows-arcade-files.txt` is not the list the pins make. Not checked: `.wal-tricks`, `WAL_FREEPLAY`, the pad layout's Coin, Start, Service and Test, where a game writes and the registry's form, seen on the A9 at each pin move as a setup built again at every start, games on free play, a save that misses what a game kept, or a game that keeps its screen size in the registry drawn in a corner; and that a game runs |
| Pinball (Visual Pinball X 10.9.0 beta, BGFX, our pin) | Its command line (`-PrefPath`, `-Ini`, `-TableIni`, `-Play`) and its running in the table's folder, where the table's script, PinMAME's `pinmame/roms/` and a video pack's `pupvideos/` are found; the `VPinballX.ini` keys the console writes (`SetupDone`, `PlayfieldFullScreen`, the playfield's size, `BGSet`, `AAFactor`, `SyncMode`, `SimulatedPlumb`, `RumbleMode`, `SoundVolume`, each `AudioSource.<source>.Gain`, `BackglassOutput`, the `ScoreView` window, and the `Input` section's devices and mappings); its name for a controller, `SDLJoy_<SDL's GUID>_<count>`, and its numbers for a button and for an axis from 0x200 (`src/input/SDLInputHandler.h`), and the plunger's and nudge's mapping strings (`src/input/PhysicsSensor.cpp`); `SDL_VIDEODRIVER` reaching its SDL; the log line `Startup done` that lifts the curtain, and the two that say a table or a machine ROM failed to start; PinMAME writing its machine memory and settings into `pinmame/nvram/` and `pinmame/cfg/`, and a table's script its high scores into `user/VPReg.ini`, which are the save (`standalone_vpx.cpp`); PinMAME starting a machine from a `<rom>.nv` already in `pinmame/nvram/`, which is how a table's own memory file starts a new player (`keepTableMemory`, `vpxBeforeStart`); and, on a machine started from empty memory, a first start's "Factory settings restored" freeze, which a Reset 10 s after `Startup done` clears (`standalone_play.cpp`, `followPinballCurtain`) | `build_files/install-vpinball.sh` stops when the build is not the pinned one, has no PinMAME plugin, lacks a library, or no longer holds a name the console writes or reads in its own text; the rest is a table started on the A9: a ROM table's first start and its second, one whose folder comes with its memory file (Beavis and Butt-Head), an original table played to its end, and one with its ROM missing |
| Vita (Vita3K, our pin) | `--frontend sdl`, the AppImage's layout and its Vulkan loader, `config.yml` keys, among them `disable-motion`, off so a stand-in DualSense's tilt reaches the game, and its reading every controller's motion into the one Vita (`motion.cpp`), which is why only player 1's stand-in carries tilt (#669), the log lines that say an install worked, its storage folders, `user.xml` (`standalone_vita3k.cpp`) | `build_files/install-vita3k.sh` asserts the layout, the one loader and the build number. Not in `tools/check-applied.sh`: the rest is not checked; a renamed `disable-motion` leaves the Vita lying still |
| Remote Play (Sunshine, our build) | Our patch (`cores/sunshine-patches/`, #297, "Sunshine: drop our patch when a stable release has it, and Steam's stream composite when Sunshine reads the whole screen"); the lines `cores/build-sunshine.sh` fills in its spec; its controllers' names, its log lines (`sunshinelog.cpp`), `prep-cmd`, `/api/` and `sunshine_state.json` (`remoteplay.cpp`; the state file only until a release with LizardByte/Sunshine#5696, `remoteplay.h`), its shaders' folder | The patch and the spec lines are asserted (the build says when the patch is upstream). The rest is the list in `build_files/install-sunshine.sh`'s header, gone through on the reference console |
| Sinden light guns (Sinden's software 2.05, our pin) | Sinden's software listing `/dev/input/by-id` and `/dev/v4l/by-id` (it quits without either, "E3" and "E2"), counting guns and taking its gun as the lowest Sinden serial port from `/sys` (`/sys/class/tty/*/device/uevent`), again every second, so in a world of one gun it drives that one; its camera's capture buffers mapped into its process while it streams, and only then, and CPU used while it does, which the launcher's watch reads; the keys of its settings file that `cabinetos-sinden` sets (`SerialPortWrite`, `VideoDevice`, `EnableRecoil`, `IAgreeRecoilTermsInLicense`, `ConsoleOutputVerbose0to2` and their gun 2 twins, and with recoil on `TriggerRecoilNormalOrRepeat` and `AutoRecoilStartDelay`), read once at its start; its stopping on SIGTERM; its calibration kept in the gun, and what it loads into the gun as it starts (its buttons, its recoil) kept there until a copy starts again or the gun loses power, loaded before it streams from its camera, which the console waits for (`gunaim.cpp`) | Its files are pinned by checksum (`build_files/install-sinden.sh`), and the launcher will not start it if a key it sets is missing; a Sinden release that stopped mapping its camera would be stopped 20 seconds after each start, the launcher logging "has not streamed from its camera". Not checked: the rest, which shows as a gun that does not aim, or, for what it loads, as a gun whose buttons do nothing in the menus after the console is turned on, or that keeps its old recoil after the switch changes |
| A light gun in NES games (#575) | FCEUmm putting its Zapper (`RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 0)`) in a port told `RETRO_DEVICE_JOYPAD`, its "Auto", after the game loads, by its own list of games in `src/ines.c`, and none in a port told nothing (`retro_set_controller_port_device` in `src/drivers/libretro/libretro.c`); the Zapper reading the light gun's trigger, aim and `IS_OFFSCREEN`, and `RELOAD` as an off-screen shot, which the console never sends it (`get_mouse_input`); its `fceumm_show_crosshair` and the value `disabled` (`coreoptions.cpp`) | The option by `--check-option-tables`. The rest is not checked: a Zapper game whose port the core stops filling shows as no `[input] the core reads a light gun` line and no border |
| A light gun in Genesis, Sega CD and Master System games (#575) | Genesis Plus GX putting the Menacer or two Justifiers in port 2 itself as a Genesis or Sega CD game loads, by the game's header, with its own aim offsets (`load_rom` in `core/loadrom.c`), and replacing it with whatever a later `retro_set_controller_port_device` on port 2 names (`libretro/libretro.c`); taking the Light Phaser (`RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_LIGHTGUN, 0)`) on either port when told, and putting it in port 1 itself as a game on its own list loads (`sms_cart_init` in `core/cart_hw/sms_cart.c`), which the word on port 1 then replaces; numbering libretro's ports by the devices present, so a gun beside a pad answers on port 2 and a second Justifier on port 3; each gun reading the light gun's aim, `IS_OFFSCREEN`, trigger, `AUX_A`, `AUX_B` and Start (`osd_input_update_internal_bitmasks`); its `genesis_plus_gx_gun_cursor` left at its declared default, `disabled`; the Light Phaser games are the home list's ("Which home games take a light gun", above) | The default by `cores/check-options.sh`, which fails a pin move that changes it. The rest is not checked: a game whose gun the core stops placing shows as no `[input] the core reads a light gun` line and no border |
| A light gun in PCSX ReARMed's gun games (#575) | PCSX ReARMed offering the GunCon (260) and the Konami gun (516) on every port (`pads[]` in its `libretro.c`), and reading the GunCon's aim as libretro's screen position across the game's own picture, off it as `IS_OFFSCREEN`, its trigger, A and B from the light gun's trigger, `AUX_A` and `AUX_B`, the Konami gun's trigger, side button and Start from the trigger, `AUX_A` and Start, each taking `RELOAD` as a shot off the picture, which the console never sends (`update_input_guncon`, `update_input_justifier`, `pl_gun_byte2`; `docs/decisions/2026-11-28-light-gun-pump-is-the-second-button.md`); a port told nothing else holding a pad; no list of gun games of its own, so the home list says which gun a game takes (`lightgun.cpp`, `takes`) | Not checked: a gun in a port the core no longer offers it on is logged (`core.cpp`); a button moved shows as a gun button doing the wrong thing in a game |
| A light gun in Snes9x's gun games (#575) | Snes9x offering the Super Scope (260), the Justifier (516) and the M.A.C.S. rifle (1028) on port 2 alone and the Justifier (2P) (772) on port 3 alone (`retro_set_controller_info` in `libretro/libretro.cpp`); the 2P one making port 2's Justifier two and read only while port 2 holds the first, so port 2 is told first (`retro_set_controller_port_device`, `report_buttons`); the aim as libretro's screen position across the game's picture, off it as `IS_OFFSCREEN`, the Super Scope's fire, cursor, turbo and pause from the trigger, `AUX_A`, `AUX_B` and Start, the Justifier's trigger and Start, its `RELOAD` a shot off the picture, which the console never sends, the rifle's trigger; its crosshair options, 0 its blank crosshair, and `snes9x_superscope_reverse_buttons` (`coreoptions.cpp`, `lightgun.cpp`); no list of gun games of its own, so the home list says which gun a game takes | The options by `--check-option-tables`. The rest is not checked: a gun in a port the core no longer offers it on is logged (`core.cpp`) |
| A light gun in Beetle Saturn's gun games (#575) | Beetle Saturn offering the Virtua Gun (`RETRO_DEVICE_SUBCLASS(LIGHTGUN, 0)`) on both ports and, with it, reading the aim as libretro's screen position, off it as `IS_OFFSCREEN` or `RELOAD`, which the console never sends, the trigger and Start (`input.c` at our pin); its putting back, as a state loads, the device each port had when the state was made (`input_StateActionDevices`), which the console undoes by telling each port again (`Core::loadState`); its moving the aim down by the picture's height less 240 lines (`offset_y`), right only on a picture of all 240 NTSC lines or of PAL's from line 16, so a Saturn gun game is shown lines 0 to 239 (`lightgun::coreOptions`, `beetle_saturn_initial_scanline` and `beetle_saturn_last_scanline`); its `beetle_saturn_virtuagun_crosshair` and the value `Off` (`coreoptions.cpp`) | The options by `--check-option-tables`. The rest is not checked: the console puts a gun only in a port whose core offers the device there and logs when none does (`core.cpp`) |
| A light gun in Flycast's gun games (#575) | Flycast offering its "Light Gun" (`RETRO_DEVICE_LIGHTGUN`) on all four ports for the Dreamcast, Naomi and Atomiswave alike, and with it reading the aim as libretro's screen position across the game's 640x480 picture and off it as `IS_OFFSCREEN` (`updateLightgunCoordinates` in `shell/libretro/libretro.cpp` at our pin); a Dreamcast gun's trigger, `AUX_A`, Start and D-pad as the Sega gun's A, B, Start and D-pad, and a board's trigger, `AUX_A` to `AUX_C`, Start, Select as coin and D-pad (`dc_lg_joymap`, `nao_lg_joymap`, `aw_lg_joymap`); the four Atomiswave games whose guns sit on the board's third and fourth buses reading the aim and trigger of the same player's port (`createAtomiswaveDevices` in `core/hw/maple/maple_cfg.cpp`); its `reicast_lightgun1_crosshair` to `4` and the value `disabled` (`coreoptions.cpp`) | The options by `--check-option-tables`. The rest is not checked: the console puts a gun only in a port whose core offers the device there and logs when none does (`core.cpp`) |
| A light gun in 3DO games (#575) | Opera offering the "3DO Lightgun" (`RETRO_DEVICE_LIGHTGUN`) on all eight ports and, with it, reading the aim as libretro's screen position across the whole picture, the trigger, Select as its Option button, and a shot off the screen as its reload, which the console never sends (`lr_input_poll_lightgun` in `lr_input.c` at our pin); putting each port's device on the 3DO's chain of controllers in port order and passing over an empty port, and reading only as many ports as `opera_active_devices` says (`lr_input_update`), which the console sets to `4`; a 3DO game reading its chain from the start, the American Laser Games titles taking player 1 and 2 from the first two devices and Demolition Man its pad only first, so whoever started the game decides the order (`lightgun::portsFor`); its `opera_hide_lightgun_crosshairs` and the value `enabled` (`coreoptions.cpp`) | The options by `--check-option-tables`, the order by `--light-gun-test`. The rest is not checked: a game that read the chain otherwise would show a gun or a pad doing nothing in it |
| A light gun in FinalBurn Neo's gun games (#575) | FinalBurn Neo offering "Lightgun" (`RETRO_DEVICE_LIGHTGUN`) on every player port (`SetControllerInfo`) and, with it, reading the aim as libretro's screen position across the game's own picture, off it as -0x8000 or `IS_OFFSCREEN`, and a game's fire 1 to fire 4, Start, coin and D-pad from the light gun's trigger, `AUX_A` to `AUX_C`, Start, Select and D-pad (`GameInpSpecialOne` in `src/burner/libretro/retro_input.cpp`); its `fbneo-lightgun-crosshair-emulation` and the value `always hide` (`coreoptions.cpp`) | The option by `--check-option-tables`. The rest is not checked: the console tells a port it holds a gun only where the core offers the light gun there and logs when none does (`core.cpp`); a button moved shows as a gun button doing the wrong thing in a game |
| A light gun in MAME 2003-Plus's gun games (#575) | MAME 2003-Plus reading each player's light gun on that player's port, beside the pad there, once `mame2003-plus_xy_device` is `lightgun`, the aim as libretro's screen position across the game's picture and off it by `IS_OFFSCREEN` (`osd_xy_device_read` and `osd_is_joy_pressed` in `src/mame2003/mame2003.c`); the gun's trigger, `AUX_A` and `AUX_B` as the player's buttons 1 to 3, its Start and Select as that player's Start and coin, its D-pad as the stick (`JOYCODE_GUN_n_*` in `src/inptport.c`'s defaults); `RELOAD` a trigger pull off the screen, which is why the console never answers it (`docs/decisions/2026-11-28-light-gun-pump-is-the-second-button.md`); and `mame2003-plus_crosshair_enabled`, declared only with a gun game loaded (`set_variables` in `src/mame2003/core_options.c`), set to `disabled` (`lightgun.cpp`, `coreOptions`) | Both options by `--check-option-tables`, against a list `cores/check-options.sh` makes with a gun game loaded as well as a vector game. The rest is not checked: a button moved shows as a gun button doing the wrong thing in a game |
| A light gun in MAME 0.289's gun games (#575) | libretro MAME reading each player's light gun on that player's port once `mame_lightgun_mode` is `lightgun`, which it reads as the game loads and which starts MAME with `-lightgun` (`libretro.cpp`, `retro_init.cpp`; `process_lightgun_state` in `src/osd/modules/input/input_retro.cpp`), off the picture by `IS_OFFSCREEN` in the bottom right corner at its `free` default; player 2's gun read on port 2 though it names one port (`retro_set_inputs` in `libretro.cpp`), so that port is told nothing and holds gun 2 all the same (`core_input.cpp`, `unnamedPort`); the gun's trigger and `AUX_A` as MAME's own gun buttons 1 and 2, `AUX_B` as button 3, its D-pad as the stick, and its Start and Select only as MAME's per-player Start and Select, while an arcade game's 1 Player Start and Coin 1 come from the pad of that port (`JOYCODE_START_INDEXED`, `JOYCODE_SELECT_INDEXED` in `src/emu/inpttype.ipp`), so the console answers a gun's Start and coin as that pad's (`core_input.cpp`, `lightgun::startAndCoinOnPad`); `RELOAD` a trigger pull, never answered; and its crosshair, which no option turns off: only a game's settings file, `cfg/<set>.cfg` in the save folder, version 10, `<crosshairs>` with a `<crosshair player= mode= />` for each of its ten players, mode 0 off, read for the game's own system alone (`src/emu/config.cpp`, `src/emu/crsshair.cpp`; `mamehome.cpp`) | `--check-option-tables` for the option. `cores/fetch-mame.sh` stops when, at the pin, where it reads a gun, the gun's Start, 1 Player Start and Coin 1, the option's name, its reading in `retro_load_game`, `-lightgun`, the settings file's version, ten players, mode 0 off, or the crosshair's element and attribute names read otherwise. Not checked: a button moved shows as a gun button doing the wrong thing in a game |

### Moved by terra at each image build, or on their own

| What | Leans on | Checked when it moves |
|---|---|---|
| The Steam tile's session | terra's `gamescope-session` and `gamescope-session-steam`: the files the tile runs, upstream's script launching the client through cardwire only when it exists, `CLIENTCMD`, `steamos-session-select` handing over to `/usr/libexec/os-session-select` | Asserted at every image build (`build_files/install-steam-session.sh`) |
| Steam never offering to format the console's drive | The session reading `/etc/gamescope-session-plus/sessions.d/steam` after its own, and Steam honouring `STEAM_ALLOW_DRIVE_ADOPT` and `STEAM_ALLOW_DRIVE_UNMOUNT` | Not checked |
| The hand-over to Steam and back | `cabinetos-session` (`steam_step`) repeats what upstream's `gamescope-session-plus` wrapper sets up before the session, and starts the session itself | Not checked against upstream's wrapper; the tile is a `tv:` check when the `steam` package moves (`ci/base-watch.txt`, Steam) |
| Steam's own files | Steam's `config/config.vdf` (Bluetooth on before its first start, `cabinetos-session`), both `libraryfolders.vdf` (`cabinetos-steam-libraries`), the `steamwebhelper` and `zenity` processes that say its first download ended (`cabinetos-steam-download`), the files it leaves outside its folder (`steam.cpp`, Remove) | Not checked, and cannot be ahead: Steam updates itself. A change shows in Steam |
| Achievements, and offline play's unlocks | rcheevos, our copy at a pinned commit (`frontend/third_party/rcheevos/VERSION`): its low-level `rc_api_*` beside its client, `rc_libretro`'s table of core names, and the form of its requests, which the offline layer reads and answers (`achievements.cpp`, `ra_list.cpp`); RetroAchievements' server answering `"Success":true`; and its MD5 (`src/rhash/md5.h`), which RomM's content hash is worked out with (`romm_snapshots.cpp`) | Not checked. The copy moves only when we move it; the server moves on its own |
| Saves made in other apps (#346, step 8) | RomM converting a stored save for an emulator through Sigil (`GET /api/saves/{id}/content` with `core`, `option` as key:value and `profile`), answering one file raw with its path in the emulator's save folder in `X-Save-Path` or several as a zip of those paths, a cartridge system's save as stored (`NATIVE_SAVE_PLATFORM_SLUGS`), 400 "can't be converted for a core" for a system it converts nothing for, and Sigil's refusals by their codes (`saves.cpp`, `romm_http.cpp`); Sigil's layout names and restore targets at the commit RomM 5.5.0-beta.2 and beta.3 build in, `a82df25` (`savetable.cpp`, `saveForm`), the shapes of a Wii and a 3DS zip it reads (`dirsave.cpp`, `ZipShape`), Sigil reading a zip of Gambatte's `.srm` and `.rtc` as a save from before it, and Saturn's `backup.ram` and `cart.ram` as its own unit names them, while it matches a zip of an emulator's own Saturn files by the asking emulator's names only (step 11; `savepush.cpp`, gather), and RomM's `may_load` rule (`savepick::mayLoad`). The console converts only Switch's saves itself (the next row) | `--save-pick-test` (each system's check of RomM's answer, the zip shapes). Each system asked both ways on the write-test RomM, 2026-11-19, and twelve games started live from other apps' saves on it: the closing notes of #722, step 8; the clock, the cartridge, PS Vita and Sega CD's shared memory on 2026-11-21, step 11's. A newer RomM's Sigil commit is read at its release |
| Switch saves from other apps (#346, the Switch step) | Sigil, our copy at the commit RomM builds in (`frontend/third_party/sigil/VERSION`), with the parts of libchdr, zlib, zstd, the LZMA SDK and tiny-AES-c its build compiles, built by `frontend/Makefile` with Sigil's own flags, none of its names exported and its zlib under zlib's `Z_PREFIX` names: a Switch dump's title ID read with the player's prod.keys (`sigil_extract_from_path`, a name's `[0100...]` when the keys cannot open it), its restore for Eden (`sigil_restore`, layout `eden`) into an empty save root, which places an Argosy upload of a device-save title from before Sigil in the device's folder, and its unit's names, `<title>/...` and `device/<title>/...`, which the console also makes and reads itself (`switchsave.cpp`; `dirsave.cpp`, `ZipShape::Switch`) | `--save-pick-test` holds the console's push to the pinned Sigil's own collect and runs its restore. Both ways with the A9's Ludo (Eden) on the write-test RomM with the game's ID cleared, and a device save between two consoles, 2026-11-22 (#722, "Switch step"). The pin follows RomM's, or moves ahead of it for one of the five reasons (`check-emulator-update`; `docs/decisions/2026-11-22-sigil-pin-follows-romm.md`): `ci/check-sigil-follows-romm.sh` fails on the 1st of each month when RomM builds in a newer commit, and `ci/check-vendored-copies.sh` holds the copy to Sigil's own files on every pull request |
| Save channels on RomM (#346) | RomM's channel and snapshot API as 5.5.0-alpha.2 has it, which RomM's documentation does not describe yet: `GET /api/channels` by several `rom_file_id`s (the person's channels on each file named), `GET /api/snapshots` by `channel_id` (a channel's history, branches with it, each state with its content hash), `POST /api/snapshots` (a `manifest` part, `save` and `state:<core>:<slot>` parts, and the save's picture as `save_screenshot`; or a save named by `copy_of`, a row of the person's that RomM copies in itself with its picture, leaving the row as it is, kept with the save's row when that row has none and drawn by the website on the channel's tile) and its answers (201, 200, 400 `missing`, 409 `branch` or `hardcore_downgrade`, and 422 naming a part whose bytes do not hash to the manifest's value, which RomM gives any file it reads as a zip because its last 64 KB hold a zip's end record (`compute_content_hash`), as Flycast's Naomi states do: such a state is left out and the push sent again, #346, phase 5), the fields of a channel and a snapshot, `channel_file_id` on a game's own entry as the file a new channel goes on, which RomM picks itself (`sync_file`: a loader such as a `.cue` first, else the first game file by name, of the files in its category "game" or in none) so that a file added to a game moves it while a channel stays on its own file, and a push into a channel refused (422) unless it names that channel's own file (#346, step 12), the heartbeat's `SAVE_SYNC` block as the sign a server has channels, and the content hash a snapshot names each save and state by: the MD5 of its bytes, or of a zip's names and their files' MD5s (`romm_snapshots.cpp`, `romm_pairing.cpp`, `romm_library.cpp`). For the save a start continues from (`savepick.cpp`, `saves.cpp`): `GET /api/saves` listing a snapshot's save among a game's saves with its `channel_id`, where a save from before channels has none; a snapshot's `device` (the client that made it) and `held_by`; and the website's "Restore as current" making a new snapshot that carries the older one's save (`restoreManifest` in its `utils/snapshots.ts`), which is why the pill goes by the save's hash. For the snapshot a game's save goes up in (`savepush.cpp`): a push whose `expected_current_id` is not the channel's current being kept as a branch with the current untouched, the 409 naming both; a second push that names that branch as its `parent_snapshot_id` and no save carrying the branch's save and states with no bytes sent, which is the website's own restore; a `label` with no `channel_id` making a channel, and `channel_id` with a `label` making it again when it is gone; a push that names no states carrying its parent's; a core it names replacing that core's slots whole and leaving every other core's as they are; `GET /api/states` by `rom_id` listing every state of the person's on the game, in every snapshot and from before channels, with its `channel_id` and its bank's `core` but no content hash; a state named by its content hash taking the bytes RomM holds in any of the person's snapshots, and `missing` naming `state:<core>:<slot>` for one it holds in none (so a state from before channels, held by no snapshot, goes up as its bytes); RomM adding its own time to the name of every file it stores, ` [YYYY-MM-DD_HH-MM-SS-mmm]` before the extension, which the console takes off to find its own copy (`savepush.cpp`); a save row's `created_at` being when RomM first stored those bytes and staying so while snapshots carry it, where its `updated_at` stays too, moving when the row itself is written again and when RomM prunes an older snapshot that held it while another still does (`_delete_snapshots` sets the row's sharing again), so a channel's save, and an app's save kept in a channel with no snapshot, is dated by `created_at` alone (`savepick::dateSaves`, `savepick::rowMadeAt`); RomM refusing an ordinary save over a hardcore current only when the push would become the current; a current's `created_at` being when RomM took it, since a push carries no time of its own; an old-style save filed under a slot going into that slot's channel and becoming its current only when its app may load the current's save, by core when the upload names one and else by emulator name (`hold_legacy_upload`), and otherwise staying in the channel with no snapshot, which a start weighs as outside channels, dated by its `created_at` (`savepick::otherRows`, `rowMadeAt`); a save row from before channels written again in place by a console on the old version (`overwrite=true`: its `updated_at` moves, its `created_at` stays) while the copy a channel holds stays as it was, which is how a start knows the row it brings in is still the one it took (`savepush::send`); and a zip's names read as UTF-8 when the zip marks them so and as CP437 when it does not, and a name holding a backslash refused (422): the console's zips mark a name only when it is UTF-8 (`dirsave.cpp`), and its hash reads an unmarked one as CP437 (`romm_snapshots.cpp`) | `--romm-snapshots-test` in CI, against answers recorded from RomM 5.5.0-alpha.2 and a zip hash computed by RomM's own function in its own container, `--save-pick-test` for the rule built on them and `--save-push-test` for a push settled against each answer. The saves list and a restore made the website's way were seen on the write-test RomM on 2026-11-18, and each answer to a push from a console the same day, a save file named in Shift-JIS stored and restored, and one whose name holds a 0x5C refused. States named in their slots, carried by a push that names none, another core's slot left as it was, the stored names' added time and a carried save's `created_at` were seen on the write-test RomM on 2026-11-19, and `copy_of` the same evening: a new row with the same content hash, the row copied untouched, the same copy again answered unchanged, a stale current answered with a branch, and the old row written again in place by an old-style upload with the channel's copy unchanged. A `.cue` added beside a CHD moving `channel_file_id` while the channel stayed on the CHD, and a push naming the `.cue` refused, were seen on the write-test RomM on 2026-11-20 (step 12). A newer RomM is read against these by hand at its release, and the whole row against RomM's documentation once it covers channels |
| Sinden light guns (#575) | The gun's firmware: its USB product string `SindenLightgun`, its two input devices on one interface named "... Mouse" (ABS_X and ABS_Y, BTN_LEFT, BTN_RIGHT, BTN_MIDDLE) and "... Keyboard" (the arrows, and KEY_1 and KEY_5 for its rear buttons, the keys Sinden's software gives its gun 1, which in the image every gun is; a gun keeps the keys a copy gave it, so the console takes KEY_2 and KEY_6, a gun 2's, as the same two buttons), its buttons as Sinden's software sets them, Sinden's defaults, kept while it has power and gone when it loses it (2026-11-29), and 0 to 32767 laid over the screen Sinden's border goes around (`lightgun.cpp`; read on the reference console, firmware 1.9, 2026-11-27). Sinden's software, 2.05: a reading of exactly 0 or 32767 on an axis whenever its camera does not see the border, in between when it does (`lightgun.cpp`, Sight; measured 2026-11-28); the D-pad held left three seconds holding the aim at exactly the middle until the trigger sets its calibration or the pump cancels it (`guncalibration.cpp`; measured 2026-11-27); its camera's exposure set once as it starts, so a change through v4l2's `exposure_time_absolute`, in 100 microseconds, holds until its next start (`guncamera.cpp`; measured 2026-11-28). | Not checked. A gun with other firmware shows as no `[lightgun] gun 1 is in` line in the log, or as a button doing the wrong thing; Sinden's software reading the border otherwise as `[guncamera] gun N swept` lines with no rung seeing it, or no sweep while the aim is lost; its calibration otherwise as `[guncal]` saying the gun's aim was not held at the middle after the hold |
