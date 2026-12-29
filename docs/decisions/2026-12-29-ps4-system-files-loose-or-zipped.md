# The PS4's system files go in RomM as one zip, or loose

- **Decided:** The PS4's own modules and fonts are taken from RomM's PlayStation 4 firmware as one zip with `firmware` in its name, laid out in any way, or as loose files, or both, the zip's copy used where both have a file. The wiki recommends the zip. Missing files stop nothing and put nothing on screen: the log names them.
- **Date:** 2026-12-29
- **Why:** There are 72 of them, and every other system that needs many files already takes one packed file (the Switch's firmware, Linux and Windows arcade). Somebody who plays PS4 games in Batocera has them in a `sys_modules` folder, and RomM does not look in folders inside `bios`, so zipping that folder is all they do. A zip also keeps the PS4's two font folders apart, where four fonts share a name and differ. Loose files keep working for whoever has them that way. The name rule is the Switch firmware's, so there is one to learn (MMagTech); the console's `bios/` is shared by every system, so it looks inside each such zip to tell whose it is, the Switch's `.nca` files from the PS4's `.sprx`. No warning on screen, because most games play without some of them.
- **Numbers:** #710 "Research: PS4 through shadPS4".
- **Replaces:** none.
