# Clear the texture-cache lookup key

The target clears the three lookup words together, then clears the last-use word and owner. Its lookup compares the three key words as one group at `0x802C5450`–`0x802C548C`. Writing the three adjacent key elements first in source emits the same seven instructions with the owner clear scheduled before the three key stores. Owner-first and chained assignments also reorder stores. Clearing the array with `memset` introduces a call. The source keeps the key assignments together, and the original routine remains linked.
