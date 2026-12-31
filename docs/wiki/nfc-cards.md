# NFC cards

Put a card on a small USB reader and its game starts, like a cartridge. Lift
the card and the game pauses.

<div class="pair">
<video width="400" src="../media/nfc-cards.mp4" poster="../media/nfc-cards-poster.webp" controls muted loop playsinline preload="none"></video>
<img src="../media/nfc-reader.svg" alt="A card on a USB reader" width="400">
</div>

The screens are recorded from the console. The cards and the reader are drawn.

With no reader plugged in, nothing about the console changes, and there is
nothing to turn on.

## What you need

- **A PN532 reader with USB.** Look for *PN532* and a USB port on it, and
  *CH340* in its description: that is the USB chip the console knows. A PN532
  board with only pins has no USB. The ACR122U and other readers don't work.
- **NTAG213, NTAG215 or NTAG216 cards or stickers.** The white card that comes
  with many readers is another kind and doesn't work. Keep cards and stickers
  away from metal.
- **A phone that can write NFC,** with a free app such as NFC Tools.

## Writing a card

1. On your phone, open the game in RomM and copy the page's link. It ends in
   `/rom/` and a number.
2. In NFC Tools, choose **Write**, **Add a record**, **URL**, and paste it.
3. Tap **Write** and hold the card to the phone.

Don't use the app's **Lock**: it makes the card permanent.

The console only uses the number, and never opens the link. One card works on
every console that uses your RomM server, for everyone, and it keeps working
if your server's address changes.

## Playing

- **Put a card on** from any screen. The game's cover drops in and it starts
  where you left off, as Resume on Home does.
- **If the console doesn't know who is playing,** it asks first, with the cover
  over the names.
- **If the game isn't on the console yet,** the cover waits with a bar under it
  while it downloads. B asks whether to stop.
- **Tap it or leave it.** Take the card away at once and the game just keeps
  going. Leave it there, and lifting it later opens
  [the pause menu](pause-menu.md). Put it back to go on.
- **Another card during a game** asks *Switch games?* Yes saves as always,
  leaves, and starts the new one.
- **After you leave a game,** lift the card and put it back to play it again.
- **Turning the console on** with a card there starts its game. Waking it from
  Sleep doesn't.

A card does nothing while a device [streams](remote-play.md), during
[LinkUp](linkup.md), a system update, formatting a drive, or setting up a light
gun, and none is read in Steam. Lift it and put it back afterwards.

## When something is wrong

| What you see | What to do |
|---|---|
| *Game not found* | The card is blank, isn't one of the kinds above, or its game is not in RomM any more. Write it again |
| *Not available offline* | Your RomM server can't be reached and the game isn't on the console. Lift the card and put it back once the server answers |
| Nothing happens | Check the reader is one of the kind above, and unplug it and plug it back in |
| *... is still downloading* | One download at a time. Wait for it, or stop it, then put the card on again |

**A game deleted in RomM and added again** gets a new number. A console that
has started it from the card before finds it by itself. On one that hasn't,
write the card again.
