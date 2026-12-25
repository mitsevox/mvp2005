# cFielderMarkers::DrawLandingSpot (0x80300F44)

GV4E69-rev0, `src/common/interface/fieldermarkers.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.
The figures say how much of the instructions is like the target, with ours of the target's.

- Draws the ring where the ball comes down. As committed 98.3%, 293 of 293 instructions. In
  `GetController(GetPitchingSide())` the target loads the batting side into r9 and ours into r0.
- Tried without a change: the side from the game's state directly, and `mControllerSlots` in place
  of `GetController`. With `GetControllerSlot(4)` of the scene: 88.5%, 290 instructions.

| C++ form | GV4E69-rev0 |
| --- | --- |
| All six constants as numbers | 53.0%, 277 instructions. |
| One of them as a number | `delay` 90.3% (292), `least` 90.6% (292), `most` and `duration` 87.1% (290), `half` and `height` 90.6% (290). |
| One of them not const | `delay` 93.0% (294), `least` 89.9% (294), `most` 91.6% (292), `duration` 92.8% (293), `half` 69.6% (333), `height` 69.5% (334). |
| `ClampToUnit` for the CLAMP macro | 54.1%, 295 instructions. |
| `mFlightTime` read at each use | 89.4%, 291 instructions. |
| `left` worked out in the if | 93.2%, 291 instructions. |
| `left` from `flown` | 97.6%, 293 instructions. |
| `spot.y` cleared before the constants | 73.4%, 293 instructions. |
| The four corners in a loop | 68.9%, 267 instructions. |
| The answer of `GetTimedFieldingPoint` tested for not 0 | 97.6%, 293 instructions. |
