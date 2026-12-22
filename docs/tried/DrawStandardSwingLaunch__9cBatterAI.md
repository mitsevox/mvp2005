# DrawStandardSwingLaunch

| Form | GV4E69-rev0 result |
| --- | --- |
| Save the angle, keep both speed endpoints in constant locals, draw the unit fraction as the launch argument | 92.59259% objdiff, 96.3% instruction likeness and 54 target-sized instructions. |
| Same source with a named const angle or a local generator pointer | 96.3% instruction likeness. |
| Named unit draw limit declared after the angle | 99.1% instruction likeness, with one additional stack store. |
| Named unit draw limit declared before the angle | 80.7% instruction likeness. |
| Separate mutable draw local | 43.0% instruction likeness. |
| One speed endpoint as a literal argument | 53.8% instruction likeness with either endpoint. |
| Reverse the two speed endpoint declarations | 88.9% instruction likeness. |

The retained form uses the exact draw inputs and places all values in the target
homes. The remaining schedule differs in the angle reload, the file pointer
adjustment and the draw limit store before the Random call.

Exact (100% objdiff) with the draw through `cTPScene::RandomFloat`.
