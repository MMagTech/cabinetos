# The light guns' calibration screen: crosshairs, the words, the camera set quietly

- **Decided:** Settings' Light gun calibration row and a gun's D-pad held
  left three seconds open one screen (#575 rule 13), anywhere: in the menus,
  and over a game, which it pauses. Sinden's software calibrates on the hold
  only where it runs, in a light-gun game and on this screen
  ([sinden-runs-only-while-aimed](2026-11-28-sinden-runs-only-while-aimed.md)):
  anywhere else the hold opens the screen, and made again there it re-aims
  the gun. The screen shows a target at the middle and, once Sinden's
  software aims each gun (about three seconds after the screen opens where
  it was not running), a crosshair for each gun plugged in, each gun in its
  own colour (gun 1 the console's cyan, gun 2 its amber), where the gun
  points; and the words "Aim at the target with the gun's sights. If the
  crosshair isn't on the target, hold the D-pad left for 3 seconds, then aim
  at the target and pull the trigger." Each gun's camera is set quietly once
  it has been aimed at the screen for a second, or when its trigger is
  pulled while its camera cannot see the screen: the target's outer ring
  fills in the gun's colour as it goes (the inner ring for a second gun set
  at once), over one small line, "Setting the camera for this room";
  meanwhile its crosshair stays, a little dimmed, where the gun was last
  seen on the screen. A gun never aimed is never swept and shows no failure.
  Then the target's middle becomes a check, and "Pull the trigger to finish"
  (Press (A) to finish to a pad), or "Couldn't see the screen" and "Pull the
  trigger to try again", or, when the console could not set the camera at
  all, "Couldn't set the camera" and the same. The finish adds "Camera set
  for this room" for half a second; every close fades out with the pause
  menu's own fade (`kOverlayFade`), into a game too.
  While Sinden's software holds a gun's aim at the middle after the hold,
  its crosshair sits there, the words stay the same, its trigger is
  Sinden's and never the screen's finish, and only that gun can leave.
- **Date:** 2026-11-28
- **Why:** the first form, a shot at the middle to start, then "Keep aiming
  at the middle", then a dot and "Press (A) to continue", confused MMagTech
  at the TV that day: nothing showed where the gun pointed while he aimed,
  "Shoot the middle" read as calibrating the aim when it set the camera, the
  dot came at the end unexplained, and "Press (A)" means nothing with a gun
  in hand. He approved this form in its words, and on trying it the same
  day asked for three changes: his crosshair blinked out while the camera
  was set (the exposures that cannot see the border lose the aim), the
  screen went away abruptly, and an idle gun on a pillow was swept and
  failed (a fallback that swept a gun three seconds after it could be,
  aimed or not, since dropped); and he never noticed the line under the
  words, looking at the target, so the target itself shows the camera being
  set. It is the console's own setup
  screen, so it shows crosshairs, which games never do (#575: each core's
  crosshair goes off, since the gun aims for real). It explains the hold, on
  this screen only: rule 13's "nothing on the console explains it" still
  holds in a game, where the hold works with nothing on screen about it.
  The camera is not judged while Sinden holds an aim, since the reading
  says nothing of it then. Reading the hold on the console's own side works
  whether or not Sinden's software sees the D-pad while the console holds
  the gun's input devices; the screen's log says whether the aim was held
  at the middle. Not over an emulator run as a program yet: none is handed
  a gun.
- **Numbers:** #575, "Sinden light guns: plug in and play gun games
  (waiting on the guns)".
- **Replaces:** this file's first form, of the same day (a shot at the
  middle first, then the camera's sweep, then the gun's aim).
