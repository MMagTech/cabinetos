# The light guns' calibration screen: two steps, the camera then the aim

- **Decided:** the Light guns panel's Calibrate row (Settings, Controllers, Light guns) and a gun's D-pad held
  left three seconds open one screen (#575 rule 13), anywhere: in the menus,
  and over a game, which it pauses. It shows a target at the middle and a
  crosshair for each gun plugged in, in its own colour (gun 1 the console's
  cyan, gun 2 its amber), where the gun points, once Sinden's software aims
  it (about three seconds after the screen opens where it was not running,
  [sinden-runs-only-while-aimed](2026-11-28-sinden-runs-only-while-aimed.md));
  and two
  steps, in order, never both at once, each named "Step 1 of 2" and "Step 2
  of 2". Step 1, "Setting the camera for this room": "Keep aiming at the
  target." A gun aimed at the screen for a second has its camera set, the
  target's outer ring filling in its colour (the inner ring for a second gun
  at once), its crosshair kept, a little dimmed, where it was last seen; a
  gun never aimed is left alone; then the target's middle becomes a check,
  "Camera set for this room". Step 2, "Check your aim": "Look down your
  sights at the target. If the crosshair isn't on it, hold the D-pad left
  for 3 seconds." The hold fills the target's ring in the gun's colour over
  the three seconds; once Sinden's software holds the gun's aim at the
  middle, "Line up your sights on the target and pull the trigger."; when it
  sets it, "Aim set" with the check. "Pull the trigger to finish" (Press (A)
  to finish to a pad), then the check for half a second and the pause
  menu's own fade (`kOverlayFade`). The hold opens the screen at step 2,
  with no step 1 after it. Sinden's software calibrates on the hold only
  where it runs: in a light-gun game the hold that opens the screen also
  puts it in calibration; anywhere else it opens step 2, and the hold made
  again there re-aims the gun. The pump or B leaves; while Sinden holds a gun's
  aim, only that gun. Over a game run in an emulator of its own (Model 2,
  Model 3, Chihiro, Lindbergh, Windows Arcade, PlayStation 3) the hold opens
  the same screen: the program is paused as its pause menu pauses it, hears
  neither a gun's aim nor its presses while the screen is up, and goes on
  once the screen has faded out.
- **Date:** 2026-11-28; over emulators of their own, 2026-11-29
- **Why:** MMagTech tried two earlier forms at the TV that day. In the last,
  one screen of words for both, the camera's setting began by itself as he
  aimed, he could not tell whether holding the D-pad left set the camera or
  the aim, and calibrating by the crosshair instead of the sights set
  nothing, since Sinden's calibration takes where the gun really points. He
  approved this form in its words. The camera comes first because the aim
  can only be set with a camera that sees the border. The hold skips step 1:
  in a game the camera is already kept and followed (docs/decisions/2026-11-28-light-gun-camera-sets-itself.md),
  the player came to re-aim, and a step 1 after step 2 would run the steps
  out of order. It is the console's own setup screen, so it shows
  crosshairs, which games never do (#575: each core's crosshair goes off,
  since the gun aims for real), and it explains the hold, on this screen
  only: rule 13's "nothing on the console explains it" still holds in a
  game. The camera is not judged while Sinden holds an aim, since the
  reading says nothing of it then. Reading the hold on the console's own
  side works whether or not Sinden's software sees the D-pad while the
  console holds the gun's input devices; the screen's log says which. Over
  an emulator of its own, because a gun game is calibrated the same way
  whichever program plays it: one rule for every game, code per program only
  where the programs differ, and none differs here, since the pause, the
  screen and the guns are all the console's.
- **Numbers:** #575, "Sinden light guns: plug in and play gun games
  (waiting on the guns)".
- **Replaces:** this file's earlier forms of the same day: a shot at the
  middle, then the camera's sweep, then the gun's aim; then one screen of
  words with the camera set quietly as the player aimed. And, over an
  emulator of its own, the hold let go untaken (2026-11-28).
