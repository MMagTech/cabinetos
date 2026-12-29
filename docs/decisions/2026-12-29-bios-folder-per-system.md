# Each system's firmware in a folder of its own on the console

- **Decided:** `bios/` holds RomM's firmware files and nothing else, in a folder for each system named as RomM's is, as `roms/` and `cache/` are. The one folder all the built-in emulators read and write is `emulators/built-in/`, with links to those files. A console that has the old heap is sorted by itself: everything moves out at the first start, and each file RomM lists goes into its system's folder when the library is next read, or when a game of that system starts.
- **Date:** 2026-12-29
- **Why:** The Switch and the PS4 both take a zip that may be named `firmware.zip`, and in one shared folder one replaced the other. A folder for each system also shows at a glance what a console has for it (MMagTech). For every system and not two, so there is one rule. The emulators' own files could not stay: Flycast keeps the Dreamcast's settings in a folder called `dc`, which is also RomM's name for the system. The programs run beside the console look through every system's folder and still tell files by what they are, so a file in an unexpected folder is found as before.
- **Not taken:** the built-in emulators given each system's own folder to write in, because each would start without the files it has written so far. RomM's short names, because two arcade folders can share one.
- **Going back to an earlier version:** it looks in `bios/` itself, so it fetches the files again. Started again on this one, what it left loose there is moved out.
- **Numbers:** none.
- **Replaces:** the `bios/` line of the folder layout in docs/PROJECT.md, open question 18, and its second note on what that shape left open.
