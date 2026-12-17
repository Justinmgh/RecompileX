# TechnicalDebt

## add Functional

- [ConvertGame](../../tools/ios/convert/Convert.cpp) (iOS on-device conversion) - the conversion runs only while RxProbe stays in the foreground: iOS suspends it in the background, and an interrupted or cancelled conversion starts again from the beginning, because finished objects are not reused. Game patches are not applied, as with `convert_game.py`. Closes when: a conversion survives leaving the app and resumes from its finished stages.
- [Link](../../tools/ios/toolchain/Toolchain.cpp) (iOS on-device conversion) - a `Game.dylib` linked on the iPhone matches the Linux link except `__unwind_info` and the UUID derived from it. lld sorts compact-unwind entries by address with `llvm::sort`, and when two entries share an address (`_rx_lookup` in Dreaming Sarah) the iPhone's libc++ and Linux's libstdc++ order them differently, so lld's merge of neighbouring entries keeps different ones. Code and data are byte-identical and the iPhone's table is valid. Closes when: lld orders entries with equal addresses deterministically on every host, or conversion checks compare unwind tables by meaning instead of by bytes.
