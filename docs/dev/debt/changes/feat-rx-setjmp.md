# recompiler

## add Functional

- [Translator](../../../core/recompiler/src/Translator.cpp) and [Jumps](../../../core/recompiler/include/rx/Jumps.hpp) (rx) - `setjmp`, `_setjmp` and `sigsetjmp` are translated inline only when a recompiled function calls them directly or through their GOT slot; a call through another function pointer, a tail jump to them or a call from a native library still reaches the libc or libkernel export, which stops with `NotImplemented` off x86-64. The translated `setjmp` saves no signal mask (0 at 88, as `_setjmp`), so `sigsetjmp(buffer, 1)` and `siglongjmp` leave the mask unchanged, and the translated `longjmp` restores MXCSR with its exception flags for all three, where FreeBSD's `_longjmp` keeps the current flags. Each thread keeps 32 jump buffers; a longjmp to one whose anchor was replaced or that another thread filled stops with `Unimplemented`. Closes when: every setjmp and longjmp a title reaches saves and restores what the console's libc does.
