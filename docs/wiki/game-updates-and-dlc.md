# Game updates and DLC

Switch, PlayStation 3 and Xbox 360 games play with their updates and DLC,
straight from your RomM server. Other systems play the game alone.

## Putting them in RomM

Use RomM's own layout: the game in a folder of its own, with an `update`
folder and a `dlc` folder inside it, then scan.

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

## Saves

The console plays your current save with whatever updates and DLC RomM has.
Take an update away and a save made with it may not load: put the update
back.

## A wrong file?

Remove it from RomM, scan, and press Play. The console follows the server:
a removed file is gone from the game at the next Play, and a PlayStation 3
game installs itself again from what is left.

## Is it in?

The game shows it: most show their version on the title screen or main
menu, and DLC appears where it belongs (new songs, maps or characters).
Nothing about updates or DLC shows on the console's own screens. A
[diagnostic report](troubleshooting.md#reporting-a-problem) has a part,
*Game updates and DLC*: for each of these games played lately, every file
at its last Play, used or left out and why: another game, another edition,
an older update, a file it cannot read, or what RPCS3 said when it refused
one.
