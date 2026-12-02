# Snd::getbits (GV4E69-rev0)

The reader extracts the requested low bits, then advances the packet cursor if the window needs another byte.

| Form | Measurement |
| --- | --- |
| Extract the mask result first, shift the saved bit window, then refill | 62.08% objdiff, 24 instructions. The masked result and remaining bit count use different registers from retail. |
| Keep the original and shifted windows as separate values and combine the original with the mask after the shifted window is saved | 64.38% objdiff, 24 instructions. The bit lifetimes agree with retail but the scheduler and register allocation still differ. |

Both forms use the existing nine-word mask table at `0x80626940`. The source keeps the second form.
