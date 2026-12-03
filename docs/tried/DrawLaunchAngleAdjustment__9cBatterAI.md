# DrawLaunchAngleAdjustment

For a large adjustment, the target interpolates within a positive or negative
angle range. In the middle band, it draws the sign branch and then the value.

| Form | GV4E69-rev0 result |
| --- | --- |
| Four constant endpoints, separate magnitude branches and the recorded Random calls | 91.91216% objdiff. The instruction trial reports 147 of 148 target instructions with 52.9% sequence likeness. |

The source spills the named draw limit and reuses different homes for the lerp
arguments. An alternate inline form needs to preserve both the unordered branch
at the magnitude threshold and the two ordered Random calls in the middle band.
