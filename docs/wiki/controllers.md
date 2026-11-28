# Controllers and Bluetooth

![Controllers in Settings](../media/settings-controllers.webp)

## Which controllers work

**Officially supported: Xbox, PlayStation (PS4 and PS5) and Switch
controllers**, over Bluetooth or USB, and the **8BitDo Arcade Stick** (see
[Fight sticks](#fight-sticks)). These are the ones CabinetOS is built and
tested around. Guitar Hero and Rock Band guitars play PlayStation 2 and 3
games as guitars (see [Guitars](#guitars)).

Other pads in the [SDL controller list](https://github.com/mdqinc/SDL_GameControllerDB)
usually work too, with no setup; the console knows hundreds of pads from
it. The original Steam Controller is expected to work; the
2026 Steam Controller needs a system update that has not arrived yet. If a pad
is not recognised or misbehaves, [report it](troubleshooting.md): the
newest list may already have it. Buttons are matched by
position, so the bottom face button is always **A** (Cross on PlayStation, B
on Nintendo). There is no button-mapping screen, except in arcade games:
their pause menu's [Controls](pause-menu.md#controls) moves the game's
buttons.

Wii Remotes have their own pairing, below.

## Pair a Bluetooth controller

1. Settings, Controllers, **Controllers**, **Add a controller**.
2. Put the controller into pairing mode (see its manual).
3. Its name appears in the list. Press **A** on it. *Paired successfully. Press
   a button on it.*
4. Press any button on the new controller. The console says which player it is.

A wired pad needs nothing: plug it in.

## Players

Up to **four players**. Each controller takes the next free number as it
connects. In a game, a controller that switches off keeps its place, and if
it was used in that game, the game pauses until any pad resumes it. A
controller nobody touched in the game can go to sleep without pausing it.

Settings, Controllers, **Controllers** lists each controller with its player.
Press one for:

- **Make player N**: swap numbers (not during a game).
- **Forget**: unpair a Bluetooth controller.

Every controller plays as the person signed in. See
[Players and accounts](players.md).

## Batteries

The top bar on Home, the Library, Search and Settings shows the battery of
each controller that reports one (**P1** to **P4**, Wii Remotes **W1** to
**W4**), with a bolt while charging. A notice says when one runs low. Some
controllers do not report their battery, such as an 8BitDo pad in one of its
modes; those show their player number alone, so you still see they are
connected.

## Rumble

Settings, Controllers, **Rumble**: on or off for every controller and every
system. It is on to start with.

## Motion

PS4, PS5 and Switch controllers have motion sensors; Xbox controllers do not.
In the games made for tilting or turning the handheld, player 1's controller
does it: Game Boy Advance cartridges with a tilt or gyro sensor, 3DS games
that use the 3DS's gyro, such as aiming by moving it, and PS Vita games that
use the Vita's. Tilt or turn the controller as the game asks.

In PlayStation 3 and Switch games every player's controller moves as that
console's controller did: tilt or turn it where a game asks you to move the
controller, such as steering, balancing or aiming. Each player's own
controller moves only their part of the game.

In Wii U games player 1's controller is the GamePad, so tilting it is tilting
the GamePad: aiming, looking around or steering where a game asks. The other
players hold Pro Controllers, which had no motion on a Wii U.

In [LinkUp](linkup.md) your friend's controller moves their part of a Switch or
PlayStation 3 game the same way, when both consoles have the newest update.
In Wii U and PS Vita games your friend is player 2, so their controller does
not tilt the game.

With a controller that has no motion sensors those games play as before, and
the parts made for motion do nothing.

## Fight sticks

The **8BitDo Arcade Stick**, paired over Bluetooth in **X mode**, plays arcade
games with a fight-stick layout: the game's buttons in the game's own order
along the top row, then the bottom. A Street Fighter-style game, which numbers
its punches first, gets its punches on top and its kicks below; other games
follow their own numbering, so Mortal Kombat II's top row is Low Punch, Low
Kick, High Punch. A game with four buttons, such as a Neo Geo game, uses the
bottom row, as the cabinet's one row did; one with one to three uses the
bottom row too. Moves that need two buttons at once take two buttons, as on
the cabinet: the combination buttons a pad gets in these games are not on the
stick. To put a game's buttons elsewhere, use [Controls](pause-menu.md#controls)
in its pause menu. Tap **Home** for the pause menu in any game. Other
games play it as an Xbox pad. Wired, or on its 2.4G receiver, it is treated as
an ordinary pad everywhere.

## Guitars

A Guitar Hero or Rock Band guitar plays every **PlayStation 2** and
**PlayStation 3** game as a guitar: the frets, the strum bar, Start, star
power, the whammy bar and tilt, over Bluetooth, a cable or the guitar's own
receiver. There is nothing to set: turn the guitar on, then start the game.
Two guitars work the same way, one per player. In every other system the
guitar plays as the controller it says it is, and it moves through the menus
like any pad.

- **Star power:** tilt the neck up, or press the guitar's View or Select
  button.
- **Pause menu:** tap **Home**, in any game.
- **Turn it on first.** A guitar turned on after the game has started plays
  as a pad until you start the game again.
- **Rock Band or Guitar Hero.** PlayStation 3 games see a Rock Band guitar,
  which every Rock Band and every Guitar Hero from World Tour on takes, so
  tilt works in all of them. Guitar Hero III and Guitar Hero: Aerosmith,
  which came before the two kinds worked together, see a Guitar Hero guitar.
  Guitar Hero Live needs its own six-button guitar.
- Settings, Controllers, **Controllers** lists it as **Guitar**.

The console knows a guitar when it says it is one: an Xbox 360 guitar, or a
controller with "Guitar" in its name.

**CRKD Les Paul (Multi Platform edition):** set the platform slider to **PC**
and the mode dial to **8**. After moving the dial, pair it again over
Bluetooth (Settings, Controllers, **Controllers**, **Add a controller**).
Dial 1 works too, but there its tilt can send nothing (always over
Bluetooth), so use View for star power.

RedOctane's Xbox 360 **Guitar Hero X-plorer** should play the same way, from
how it is documented; it has not been tried on a console yet. A wireless Xbox
360 guitar on Microsoft's own Xbox 360 receiver shows as a pad and plays as
one.

## Sinden light guns

Plug in one or two Sinden light guns and play light-gun games: nothing to
install or set up. The first gun plugged in is player 1's. They can stay
plugged in while you play anything else. For what each button does, see
[Buttons and shortcuts](navigation.md#a-sinden-light-gun).

Settings, Controllers, **Controllers** lists each as **Light gun** with its
player, after the controllers, and the gun you last pressed a button on has a
dot. Press a gun and choose **Make player N** to swap the two guns; the order
stays the same the next time the console starts. A gun never takes a
controller's place, so a gun and a controller can both be player 1.

The top bar shows a small gun and its number for each gun plugged in, beside
the controllers.

**The picture is flat.** In a light-gun game a white border goes around the
screen for the gun to aim by, and a [screen look](picture.md#screen-looks)
that curves the picture, CRT geom or CRT lottes, is drawn flat, its scanlines
kept, so a shot lands where the gun points.

**The camera sets itself.** The console keeps each gun's camera at a setting
it sees the white border at, remembered for each gun and TV, and finds a new
one by itself when the gun keeps losing the border, as when the room gets
brighter.

**Calibration.** Settings, Controllers, **Light gun calibration**: each gun's
crosshair shows where it points. Aim at the target for a few seconds while the
console sets the camera for the room, then pull the trigger to finish. If the
crosshair isn't on the target, **hold the gun's D-pad left for three seconds**,
then aim at the target and pull the trigger: that re-aims the gun (Sinden's own
calibration, kept in the gun). The hold works in the menus and in light-gun
games too: the game pauses and the same screen opens. The pump leaves.

**Recoil** is off to start: Settings, Controllers, **Light gun recoil**. On,
it is the same in every game: a tap kicks once and holding the trigger keeps
kicking. Sinden's licence advises against recoil for anyone under 18.

## Wii Remotes

Real Wii Remotes play Wii games, pointer included. **TechKen's Wii Remote Plus
copies are the only officially supported Wii Remote**, MotionPlus included.
Other Wii Remotes, Nintendo's own included, may work, but no fixes or promises
are made for them. On Nintendo's own Remotes MotionPlus cannot work: Linux
turns it off whenever a game turns it on.

1. Settings, Controllers, **Wii Remotes**, **Pair a Wii Remote**.
2. Press the red **sync** button on the Remote (under the battery cover).
3. *Wii Remote paired.* After the first one, the console asks where your
   **sensor bar** is: above or below the TV.

In the menus a Wii Remote held upright works like a pad: the d-pad moves, **A**
selects, **B** (the trigger) goes back, **+** is Start. It switches itself off
after five minutes untouched outside a Wii game.

Wii games that need a Remote are greyed (*Needs a Wii Remote*) until one is
paired. A game that requires MotionPlus, such as Wii Sports Resort, Red Steel 2
or Skyward Sword, is greyed (*Needs MotionPlus*) until a TechKen Remote is
paired; a Nintendo Remote alone does not un-grey it. A game where MotionPlus
is optional plays on either. In any game, hold the Remote's **HOME** button for
a second for the console's pause menu. In a Wii game a short press is the
game's own HOME menu. A Wii Remote starts only Wii games: Play on any other
game says *Needs a controller*. While only Wii Remotes are on,
any other game says *Needs a controller* after its name, until another
controller is on. While no Remote is on, a Wii game that needs one says
*Needs a Wii Remote*, and Play on it says the same:
turn a Remote on, then press Play.

## In-game shortcuts

Off to start with. Turn on **In-game shortcuts** in Settings, Controllers, and
the Home (Guide) button gains shortcuts for save states, rewind, fast forward
and screenshots. See [Buttons and shortcuts](navigation.md#in-game-shortcuts).
