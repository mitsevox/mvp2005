# SNDDRV_freeaxvoice (GV4E69-rev0)

The driver clears its sample address and releases the channel. It either frees
the hardware voice at once, detaches a voice reclaimed by AX, or marks it for
the next frame. All three paths reach the ownership flag check.

| Form | Measurement |
| --- | --- |
| Explicit mode branches and a shared conditional ownership update | 99.927536% objdiff, 69 instructions. GCC branches directly to the epilogue when the mode 2 check already found the ownership flag set. Retail branches to the shared flag check first. |
| Common label for the final ownership check or separated mode 2 guards | The same branch destination difference. |
| Move the flag predicate into the mode comparison | 71 instructions, with changed register allocation and a second mode test on a failed flag check. |

The source keeps the explicit mode branches. The original driver object remains
linked.
