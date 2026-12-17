# TechnicalDebt

## add Functional

- [ReadLinkLibrary](../../tools/ios/probe/LinkInputs.cpp) (iOS link inputs) - refuses a library that re-exports a whole library (`LC_REEXPORT_DYLIB`): its stub would also need the re-exported library's stub, found through its run paths, and library selection would need that library's exports. No RecompileX library does this; symbol re-exports inside an export trie are supported. Closes when: a library with `LC_REEXPORT_DYLIB` links through stubs to the same output as through the real library.
