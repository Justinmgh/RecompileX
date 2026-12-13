# libc

## add Functional

- [Guest arena on a host with a small address space](../../../core/libs/prx/libc/src/GuestArena.cpp) (libc) - on Apple, when the host stops granting address space below the console's application area end (an iPhone ends at 512 GiB even with extended virtual addressing), the arena keeps only the lower half of what it reserved above the default allocation start and returns the rest to the host, so the host still has room for its own mappings. Guest mappings that need addresses above that point fail, and the AMM window at 8 TiB is not reserved there.
