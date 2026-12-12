# Field map: dimensions and how the robot uses them

Code: `srcS2/location/field_map.h/.cpp`, values in `field{...}` in `srcS2/main.cpp`.

![Field map with dimensions in inches](field_map.svg)

To change the drawing: edit the numbers in `D` at the top of `docs/make_field_svg.py`, then run
`python docs/make_field_svg.py docs/field_map.svg`. Keep `main.cpp` (mm) in step with it.

## Field frame
- **u** = distance along the field from the **red end wall** (0) to the blue end wall (144 in).
- **v** = distance across from the **bottom wall** (0, the long wall *without* ramps) to the top wall (60 in, ramp side).
- The blue side is the red side **mirrored end to end** (u → 144 − u).
- The code works in **mm**; the robot's map is in **Vive units**, built from 4 corner Marks + the dimensions below.

```
  v=60  F7 ─── F6          P3 ────────── P2          F3 ─── F2     top wall (ramp side)
        │      │  ramp A   │  platform   │  ramp B   │      │
        │      F5 ──────── P0 ┬──┬── ┬──┬ P1 ──────── F4     │
  red   │                     │R │   │B │ dead zones        │   blue
  end   ┃ low goal              high goals                  ┃ low goal
        │                                                   │
  v=0   F0 ──────────────────────────────────────────────── F1    bottom wall
        u=0                                                 u=144 in
```

## Dimensions (what goes in `main.cpp`)

| Setting | What it is | in | mm | From |
|---|---|---:|---:|---|
| `markBackMm` | Robot backed into a corner: end wall → the point the robot reports as its position (back edge → Vives 44.5 mm, + `viveForwardMm` 44) | 3.48 | 88.5 | measured |
| `markSideMm` | Robot backed into a corner: side wall → robot center (half the robot's width) | 3.5 | 88.9 | measured |
| `lengthMm` | Field length, end wall to end wall | 144 | 3657.6 | rules |
| `widthMm` | Field width, bottom wall to top wall | 60 | 1524 | rules |
| `rampStartMm` | End wall → bottom of the ramp, along the top wall | 16.5 | 419.1 | rules |
| `rampLengthMm` | Ramp length, bottom → platform | 37.5 | 952.5 | rules |
| `rampDepthMm` | Ramp + platform depth from the top wall (eats into the floor) | **20.5** | 520.7 | measured (rules: 19.5) |
| `lowGoalCenterMm` | Bottom wall → middle of the low goal opening, along the end wall | 29.5 | 749.3 | measured |
| `lowGoalWidthMm` | Low goal opening width | 5 | 127 | rules |
| `highGoalOffsetMm` | Top of the ramp (platform corner) → start of the high goal basket, along the platform edge | 3 | 76.2 | measured |
| `highGoalWidthMm` | High goal basket width along the platform edge | 5 | 127 | rules |
| `deadWidthMm` | Dead zone width along the platform edge, centered on the basket | 8 | 203.2 | measured |
| `deadDepthMm` | Dead zone depth out from the platform edge onto the floor | 5 | 127 | measured |

Robot size (for reference, not used by the map): 10 in front to back, 7 in wide (2 × 3.5).

## Where everything ends up (red side; blue = 144 − u)

| Shape | u (along) | v (across) |
|---|---|---|
| Floor | whole field, minus the ramp/platform strip | 0 – 60, strip cut out above v = 39.5 between u = 16.5 and 127.5 |
| Ramp A (red) | 16.5 – 54 | 39.5 – 60 |
| Platform | 54 – 90 (36 wide) | 39.5 – 60 |
| Ramp B (blue) | 90 – 127.5 | 39.5 – 60 |
| Red low goal opening | 0 (end wall) | 27 – 32 |
| Red high goal basket | 57 – 62 | on the platform edge, v = 39.5 |
| Red dead zone | 55.5 – 63.5 | 34.5 – 39.5 |
| Blue high goal basket | 82 – 87 | v = 39.5 |
| Blue dead zone | 80.5 – 88.5 | 34.5 – 39.5 |

Platform edge v = 60 − 20.5 = 39.5. Platform width = 144 − 2 × (16.5 + 37.5) = 36.

## The 4 Marks (Vive units)
Back the robot into each corner (back against the end wall, side against the side wall), tap **Refresh** on the phone page,
and copy the **Position** `(x, y)` into `main.cpp`:

| Setting | Corner | Mark point in field inches |
|---|---|---|
| `redBottom` | red end, bottom wall | (3.5, 3.5) |
| `blueBottom` | blue end, bottom wall | (140.5, 3.5) |
| `blueTop` | blue end, top wall (ramp side) | (140.5, 56.5) |
| `redTop` | red end, top wall (ramp side) | (3.5, 56.5) |

`toVive()` blends these 4 to place every other shape, so a rotated, stretched or skewed Vive frame is handled.
**Lighthouse moved? Re-Mark only these 4.**

## Open checks
- **Low goal center 29.5 in:** the rules drawing's goal box (10–35 in from the bottom wall) would put it at 22.5. Make sure it was measured from the bottom wall (no ramps).
- **Platform height (8.5 in):** shapes on the ramp/platform are placed from floor Marks; the Vive may read slightly differently up there. If the zone readout is wrong only on the platform, add a correction.
- **Ramp depth 20.5 in** is used for both the ramps and the platform (one straight edge). If the platform is a different depth than the ramps, the code needs a separate setting.
