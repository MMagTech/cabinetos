# A card on an NFC reader is a cartridge

- **Decided:** A card put on a PN532 reader starts the RomM game whose number is on it, as Home's Resume does, for whoever is signed in. Left there it is a cartridge: lifting it pauses, putting it back goes on. Taken away before the game runs it was a tap, and nothing pauses.
- **Date:** 2026-12-30 (MMagTech)
- **Why:** An NES is understood by everybody, and a tap still works for a card kept on a shelf. Which of the two is meant is looked at once, as the game comes up, so nobody has to choose in a setting.
- **No reader, no feature:** few people will have one, so there is no setting, no menu row and nothing on the screen without it.
- **One kind of reader:** a PN532 behind a CH340 USB chip, the one that was tried. The console asks such a chip once what it is and leaves anything else alone, because a light gun is a serial device too. Another chip is one line in `nfc.cpp` and one in the udev rule, added once somebody has tried it.
- **Only the number:** the card holds the game's page in RomM, which a phone can copy, and the address in it is never opened. A card from a stranger can start a game of yours and nothing else.
- **A new number is found, never guessed:** RomM numbers a game again when it is deleted and added. The console keeps the hash, the system and the file name of what each card started, and takes one exact match or says "Game not found".
- **Turned on, not started again:** a card already there starts its game only on the console's first start after it is turned on. A game that crashes the console would otherwise start itself for ever.
- **The cover drops** only for a card, and it only ever means a game is on its way. Play keeps its black curtain.
- **Waiting for a download:** the cover waits with a bar and B stops it. Going on in the background was turned down: a game that starts by itself later, over something else, is worse than a wait.
- **Not during a stream:** while a device streams, a card starts, pauses and asks nothing, as the room's controllers do nothing: the console is whoever streams. Tried on the television first, where "Switch games?" came up in the stream.
- **Numbers:** #892
- **Replaces:** none
