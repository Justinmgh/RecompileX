# libkernel

## add Functional

- [Guest main stack on Apple with the recompiler](../../../core/libs/prx/libkernel/Pthread/src/Thread.cpp) (libkernel) - with `APS5_RX_GUEST` on Apple, `EnterGuestMainStack_nid_no_patch` maps an 8 MiB stack anywhere in host memory, not at the console's main stack address as on Linux, and does not size it from the title's process parameters. The guest thread record still reports the host thread's stack, so `scePthreadAttrGet` on the main thread returns the host range.
