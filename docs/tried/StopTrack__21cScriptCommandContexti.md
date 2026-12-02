# Stop a script track

Only the selected frame's active word is cleared, and a negative frame index makes the call a no-op. The direct indexed form measured 77.22222% in objdiff and separate index addition. The selected track reference measures 81.666664%. It keeps the guard and one flag store, but emits an indexed load and a separate address update in place of the target's update-indexed load.
