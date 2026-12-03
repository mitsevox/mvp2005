# cScriptCommandContext::GetControlTimeRemaining

The retained source queries the two track timers and uses the target's ordered comparison to choose the result. It matches 25 of 28 normalized instructions and measures 89.07143% in objdiff. A trial that initialized the result to zero before either query matched 28 normalized instructions, but the initial value was never read and the literal audit failed on the grouped pool at 0x805CAD38. The retained source initializes the result from the comparison. The pool remains as before and the unit remains NonMatching.
