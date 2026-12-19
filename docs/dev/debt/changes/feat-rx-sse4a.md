# recompiler

## add Functional

- [Translator](../../../core/recompiler/src/Translator.cpp) (rx) - `insertq` and `extrq` keep the destination's upper 64 bits, which AMD documents as undefined, and give a length-plus-index past 64 the masked result of the formula, not a measured one. The guest's CPUID (`src/Cpu.cpp`) still reports no SSE4a, so code that checks for it at run time takes its other path; titles built for Zen 2 use the instructions without checking. Closes when: the bits AMD leaves undefined are measured on Zen 2 and CPUID reports SSE4a.
