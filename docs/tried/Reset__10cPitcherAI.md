# Pitcher AI reset

GV4E69-rev0 `0x8022E748`. The reset clears the delivery count, calls the delivery-input reset on
`this + 0xC`, clears the offered-pitch count and first slot, resets the pitch state, and then
initializes the delivery flags and timer. The five trips through the retail loop at
`0x8022E780..0x8022E788` each address slot zero. The count hides the remaining slots until
the next list rebuild.

- Direct member access kept the delivery-input address live for the reset call only and emitted
  33 instructions for 34 retail instructions (56.72% instruction similarity before naming the
  pooled reset dependency).
- The submitted subobject reference preserves the 34-instruction shape. Objdiff gives 99.79412%.
  The remaining difference is the order of the final independent flag and timer stores.
- Alternative store order and chained zero assignments reached 94.12% per the instruction-only
  comparison. They did not settle the store schedule.

Exact (100% objdiff) with the delivery input's fields cleared in one inline `DeliveryInput::Reset` and the state's flags stored in the order `mUnk78`, `mUnk80`.
