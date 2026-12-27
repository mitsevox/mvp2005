# cTicketPrices::cTicketPrices (0x80595B64)

Sets the prices of the five seat sections. All 72 instructions are there. For the last section the target loads the
number of the name (`li r5,5654`) before it copies the 500 to the second register that takes it (`fmr f4,f2`), and the
compiled form does it the other way round. The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The committed form | 97.2% objdiff; 98.6%, 72 instructions of 72. |
| The number of the section or of the name in a counter | 98.6%, 72 instructions. |
| The last name in a local | 98.6%, 72 instructions. |
| 500 as an int, or `this->SetRange` | 98.6%, 72 instructions. |
| 500 in a `const float` local for both places | 87.7%, 74 instructions. |
| 500 in a local for the lowest price only | 88.3%, 73 instructions. |
| An empty `do { } while (0)`, as a removed debug macro leaves one, before the last call | 95.8%, 72 instructions. |

The first form is kept. On 2026-12-27 fake matches were tried too, about 6,400 forms with tests that do nothing and
values set twice, in front of each call and in the constructor of the base: none is identical.
