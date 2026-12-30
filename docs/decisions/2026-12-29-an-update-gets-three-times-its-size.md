# An update gets three times its size, whatever the drive

- **Decided:** a system update always comes before cached games. Before one
  starts, the console clears cached games, longest unplayed first, until three
  times the download and 2 GB more are free, and never less than the 8 GB
  reserve and the save floor. ostree keeps back 1 GB of the drive, set by
  `cabinetos-update`, instead of its own 3%. Downloads and saves are never
  cleared for it: without the room it does not start and says "Not enough
  space. Remove some downloads". The drive a console needs is stated as 128 GB,
  256 GB recommended and needed for Steam, 512 GB or more for big games.
- **Date:** 2026-12-29
- **Why:** cached games fill the drive by design and no menu clears them, so a
  player could not make the room an update lacked. 3% of a 2 TB drive is
  61 GB, far more than the console ever cleared, so even a 166 MB update was
  refused; newer ostree itself keeps back no more than 1 GB. An update is
  written unpacked, beside the version running: the whole of 2026.12.29.2,
  6.35 GB packed, took 17.6 GB free, 2.8 times (measured 2026-12-29), and a
  new Fedora replaces nearly all of it. The room is worked out from each
  update and not kept free at all times, which would cost a small drive about
  10 GB of games for an update that comes twice a year. It grows with the
  system, and `ci/check-unpacked-size.sh` warns before three times is too
  little.
- **Numbers:** #900 (A drive full of cached games can stop system updates, on
  any drive size)
- **Replaces:** the reserve alone as an update's room
  ([cache-keeps-room-for-saves-and-updates](2026-11-30-cache-keeps-room-for-saves-and-updates.md)).
