# Base options initialization at 0x80268E90

The constructor enables three options, resets their state and two estimate
fields, and prepares the current base and up to two farther ones.

| C++ form | GV4E69-rev0 objdiff |
| --- | --- |
| Walk the options with an advancing pointer | 72.304344%. The compiler uses an end-pointer comparison and fixed-offset member stores. |
| Index the three records and name the current option by reference | 84.333336%. The loop uses the count register, but the member stores and base-cap loads differ from retail. |

The indexed form stays in the comparison-only runner object.

Exact (100% objdiff) with the indexed records and an inline `Status::Set` for the two leading words.
