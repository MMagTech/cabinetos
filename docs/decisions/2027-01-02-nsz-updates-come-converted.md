# Switch updates and DLC kept as NSZ come down converted

- **Decided:** A Switch update or DLC kept in RomM as `.nsz` or `.xcz` is asked of RomM converted, as the game itself is, and used as the `.nsp` or `.xci` that comes. One that cannot be converted, or with conversion turned off, is left out: the game starts without it, and only the log and the diagnostic report say so. Where RomM holds the same file as `.nsp` too, that one is used.
- **Date:** 2027-01-02
- **Why:** Eden reads only `.nsp` and `.xci` from a content folder (its `registered_cache.cpp`, ScanDirectory). A player who converted a whole library to save space lost every update and DLC without being told. RomM 5.5.2 converts any one file of a game, whatever folder it is in, so the console carries no converter and keeps no second copy. A game that plays today never stops starting because of an update, and the screen stays quiet as for any other update left out ([updates-newest-and-every-dlc](2026-12-04-updates-newest-and-every-dlc.md)).
- **Numbers:** #922 "Switch updates and DLC kept as NSZ are not used", #877 "Play games in formats we can't open, through RomM's converter", #181 "Updates and DLC as separate files in RomM (Switch, PS3, Xbox 360)".
- **Replaces:** no-nsz-updates (2026-12-04), which left them out because none had been seen in a player's library.
