# cBenchTeam::AddPlayerID (0x8017940C)

Ignores zero IDs, stops on a duplicate, and inserts at the first empty slot among 25 candidates.
The submitted search followed by a store gives 34.09% in objdiff. ProDG keeps a running byte
offset and joins the two exit-to-store branches. Retail calculates the index after each failed
probe and has a separate first-slot store.

In the normalized instruction comparison, the straightforward counted loop with a store in its
body scored 36.8%. A duplicate-guarded loop with the store in its body scored 37.2%, and saving the
candidate in a loop variable scored 31.1%. The submitted loop, which stops scanning once it finds
the empty slot, scored 57.8% in that comparison.
