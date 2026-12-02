# THREAD_yield

Target `GV4E69-rev0`, address `0x803FFFA8`, RealSystem's measured ProDG 3.9.3 `-O2` profile.

The routine sign-extends the millisecond count before multiplying by the integer tick rate
`OS_BUS_CLOCK / 4000`, then calls the signed 64-bit thread delay. The retail body reads the clock
word through base `0x80000000` with a displacement of `0xF8`.

| Form | `trial.py` | What differs |
| --- | ---: | --- |
| `OSMillisecondsToTicks((OSTime)milliseconds)` | 73.5%, 25 instructions | The compiler materializes `0x800000F8` with a separate `ori`. This changes the clock load and the registers used by the division. Objdiff measures 78.1%. |
| Save `OS_TIMER_CLOCK / 1000` as an `OSTime` tick rate, then multiply | 61.2%, 25 instructions | Uses the same absolute load and changes the multiply's register allocation. |
| Save `OS_BUS_CLOCK` in a local and divide by 4000 | 73.5%, 25 instructions | Emits the same sequence as the SDK macro. |

The SDK macro expresses the timing conversion directly and the unit remains `NonMatching`.
