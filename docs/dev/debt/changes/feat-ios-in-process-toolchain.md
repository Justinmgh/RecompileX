# TechnicalDebt

## add Functional

- [Compile](../../tools/ios/toolchain/Toolchain.cpp) (iOS in-process toolchain) - assembler messages from `cc1as_main` go to standard error instead of the returned diagnostics, and an LLVM fatal error in the compiler or assembler still ends the process, as it ends `clang`; only lld recovers from its own fatal errors. On the phone either ends the app's conversion with no message on screen. Closes when: assembler messages are captured and a fatal error is reported as a failed compile that leaves the app running.
