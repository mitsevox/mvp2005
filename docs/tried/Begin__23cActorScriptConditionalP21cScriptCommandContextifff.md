# cActorScriptConditional::Begin (0x80151B48)

Target GV4E69-rev0, existing script_all compile profile.

| Form | Objdiff | Instruction trial |
| --- | ---: | ---: |
| Store a separate roll before comparing with the configured odds | 95.66% | 86.3%, 52 instructions versus 50 |
| Compare the normalized random draw directly with the configured odds | 99.48% | 74.0% instruction equality, 50 instructions on both sides |

The direct expression preserves the enabled check, debug arguments, random conversion, comparison and sequence start. It removes the unnecessary stored roll. The compiler uses a smaller frame and places the random range and scene receiver loads differently. The remaining source-shape difference is unresolved.
