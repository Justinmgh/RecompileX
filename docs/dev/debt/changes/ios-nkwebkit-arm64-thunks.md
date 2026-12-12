# libSceNKWebKit

## add Functional

- [ARM64 copies of the assembly exports](../../../core/libs/prx/libSceNKWebKit/src/ForwardExports.cpp) (libSceNKWebKit) - [ForwardExports.cpp](../../../core/libs/prx/libSceNKWebKit/src/ForwardExports.cpp), [DelegatingExports.cpp](../../../core/libs/prx/libSceNKWebKit/src/DelegatingExports.cpp) and [FrameForwardExports.cpp](../../../core/libs/prx/libSceNKWebKit/src/FrameForwardExports.cpp) hold each of their 400 tail-jump exports twice: the x86-64 assembly and an ARM64 translation of it for iOS, where `%rdi` is `x0`, `%rax` is `x16`, `test` and `jz` are `cbz`, and the object offsets and virtual slots are the same. A change to one copy has to be made to the other until both are generated from one table.
