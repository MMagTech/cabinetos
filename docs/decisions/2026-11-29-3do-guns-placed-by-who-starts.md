# On the 3DO, whoever starts the game decides where the guns go

- **Decided:** in every 3DO light-gun game, one rule for all of them, the
  press that started the game decides the order of the controllers and
  guns. Started by a gun's press on Play: gun 1 in port 1, gun 2 in port 2,
  and every controller in the ports after them, none dropped. Started any
  other way (a controller, a Wii Remote, LinkUp, a Resume, a state): every
  controller in the port it has with no gun, and the guns after them. With
  no gun plugged in, the ports are those of any 3DO game, however it
  started. Gun 1's Start, D-pad, pump and front right press player 1's
  controller wherever it is. A gun plugged in mid-game goes into its port
  only while it is empty, never in place of a controller. The fact is the
  launch job's `startedByGun`, set where Play is pressed, so the same rule
  can serve other systems.
- **Date:** 2026-11-29
- **Why:** a 3DO game reads its chain of controllers from the start, and
  the games want opposite orders. The American Laser Games titles take
  player 1 from the first device on the chain and two players only from
  the first two (Crime Patrol's manual; with a pad first, "1 PLAYER" never
  became "2 PLAYER" and the one gun played as player 2). Demolition Man
  takes a pad only first on the chain: behind a gun its title ignored the
  pad. A player who starts with a gun means to play with it, and one who
  starts with a controller must see nothing change: guns never affect
  anyone not using them.
- **Numbers:** #575, "Sinden light guns: plug in and play gun games
  (waiting on the guns)".
- **Replaces:** the 3DO's gun 1 in port 1 with the pad beside it in port 2,
  whoever started the game (commit 21d652bf, #575), which no decision file
  recorded.
