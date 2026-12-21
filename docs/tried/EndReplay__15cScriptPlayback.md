# cScriptPlayback::EndReplay

`src/common/script/scriptcontext.cpp`, 99.25% (objdiff). Every instruction is present and in order. Only registers differ, in the store of the view's time: the target holds the scene in r10 and the view in r11 (0x8016A744, 0x8016A758), and ours holds both in r9.

Tried, without a change in the registers:

- the scene or the view in a local, and both in either order
- `SetTime` taking its argument by value and by const reference, and a direct store to the member
- `cScene::GetLiveTime` with its result in a local, with a division by 60 and with a float cast of the frame count
- the replay test and the clear of `mReplay` in inline members of the view
