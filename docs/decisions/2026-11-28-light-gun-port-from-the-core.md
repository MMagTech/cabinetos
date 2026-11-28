# A core that knows its gun games keeps its own choice of gun port

- **Decided:** on the NES, FCEUmm puts the Zapper in each game's port
  itself, from its own list of games, and the console never overrides it:
  ports 1 and 2 are told the core's "Auto" in every NES game, whoever is
  playing, and port 5 is told as before. The console learns which port holds the gun, and
  that the game is a gun game at all, from the ports the core reads a light
  gun from; gun 1 answers on the first of them. The border goes up once
  the core has read a gun and a gun is plugged in.
- **Date:** 2026-11-28
- **Why:** FCEUmm already knows which games take a Zapper and in which
  port (its `src/ines.c`, by each game's CRC; Duck Hunt's is port 2), and
  #575 rule 3 forbids a list of our own that a game could be missing from.
  The console used to tell port 2 "nothing" when no second player sat
  down, which unplugged Duck Hunt's Zapper. libretro has no call by which a
  core says which device it chose, so reading where it asks for a gun is
  the only way to know. A port 2 told "Auto" in a game that takes no gun
  holds a pad nobody presses, as on the real console.
- **Numbers:** #575, "Sinden light guns: plug in and play gun games
  (waiting on the guns)".
- **Replaces:** none.
