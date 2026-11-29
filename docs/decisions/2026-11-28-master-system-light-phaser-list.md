# The Master System's Light Phaser games are a list in the console, by ROM

- **Decided:** a Master System game takes the Light Phaser when the CRC32
  of its ROM is one of thirteen in `lightgun.cpp`: every dump No-Intro lists
  of the games Batocera's `gamesdb.xml` marks as gun games, except Assault
  City's pad version and Hang-On & Safari Hunt. The list is written in the
  source, with the two sources' versions beside it, not read in CI. With a
  gun plugged in, gun 1's Phaser goes in port 1 and gun 2's in port 2, and
  port 2 holds a pad otherwise, which gun 1 and player 1's pad press.
- **Date:** 2026-11-28
- **Why:** Genesis Plus GX picks no Light Phaser itself, so the console
  has to know (#575, "To decide" 2, which names Batocera's list). Batocera
  matches by name, which cannot tell Assault City's two versions apart and
  would put a Phaser over the pad in its pad version; names on a server can
  be anything ("Rambo III.7z"), while the ROM is what it is. Hang-On &
  Safari Hunt is left out because Hang-On is a pad game in port 1. Thirteen
  games on a system that gets no new ones do not need a download in the
  build. A dump the list lacks plays with pads, as before. Operation Wolf's
  grenades and Laser Ghost's special weapon are on a pad in port 2.
- **Numbers:** #575, "Sinden light guns: plug in and play gun games
  (waiting on the guns)".
- **Replaces:** none.
