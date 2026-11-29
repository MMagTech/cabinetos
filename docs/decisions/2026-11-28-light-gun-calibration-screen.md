# The light guns' calibration screen: two steps, the camera then the aim

- **Decided:** the Light guns panel's Calibrate row (Settings, Controllers, Light guns) and a gun's D-pad held
  left three seconds open one screen (#575 rule 13): in the menus, and over a
  light-gun game, which it pauses. Never over any other game: a hold made
  there, or while first run or the server wait has the screen, is dropped,
  not kept for later. It shows a target at the middle and a
  crosshair for each gun plugged in, in its own colour (gun 1 the console's
  cyan, gun 2 its amber), where the gun points, the whole time; and two
  steps, in order, never both at once, each named "Step 1 of 2" and "Step 2
  of 2". Step 1, "Setting the camera for this room": "Keep aiming at the
  target." A gun aimed at the screen for a second has its camera set, the
  target's outer ring filling in its colour (the inner ring for a second gun
  at once), its crosshair kept, a little dimmed, where it was last seen; a
  gun that has not seen the screen for three seconds has its camera set as
  if its trigger were pulled; then the target's middle becomes a check,
  "Camera set for this room". Step 2, "Check your aim": "Look down your
  sights at the target. If the crosshair isn't on it, hold the D-pad left
  for 3 seconds." The hold fills the target's ring in the gun's colour over
  the three seconds; once Sinden's software holds the gun's aim at the
  middle, "Line up your sights on the target and pull the trigger."; when it
  sets it, "Aim set" with the check. "Pull the trigger to finish" (Press (A)
  to finish to a pad), then the check for half a second and the pause
  menu's own fade (`kOverlayFade`). The hold opens the screen at step 2,
  with no step 1 after it. The pump or B leaves; while Sinden holds a gun's
  aim, only that gun.
- **Date:** 2026-11-28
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
  game. A camera that cannot see the screen at all, as in the bright room of
  2026-11-28 at 09:50, left the screen showing a target and no crosshair,
  waiting on a trigger pull nothing asked for, so its search starts by
  itself after three seconds; a gun put down is swept too, to no harm. Over
  any other game a gun does nothing but the pause menu's hold
  (#575 rule 3), so the hold opens nothing there; and a hold the console
  could not take when it was made opened the screen later, out of nowhere,
  when Home appeared. The camera is not judged while Sinden holds an aim, since the
  reading says nothing of it then. Reading the hold on the console's own
  side works whether or not Sinden's software sees the D-pad while the
  console holds the gun's input devices; the screen's log says which. Not
  over an emulator run as a program yet: none is handed a gun.
- **Numbers:** #575, "Sinden light guns: plug in and play gun games
  (waiting on the guns)".
- **Replaces:** this file's earlier forms of the same day: a shot at the
  middle, then the camera's sweep, then the gun's aim; then one screen of
  words with the camera set quietly as the player aimed. And the hold opening
  the screen over any game and keeping a hold for later, and a gun never
  aimed left alone, until 2026-11-29 (the light guns' audit, findings 3 and
  6).
