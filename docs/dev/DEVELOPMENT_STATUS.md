# RecompileX development status

**2026-12-14 · Local validation and iPhone feasibility · Published on `icbto09/RecompileX` main**

## Current development objectives

- Investigate the Dreaming Sarah crash once the crash evidence and reproduction
  instructions arrive. Any fix must apply to the underlying behavior across titles.
- Target fully offline, on-device PS5 recompilation on iPhone. First demonstrate
  generation, signing, loading and execution of a small ARM64 Mach-O on the phone.
- Keep this document current for Codex and the Game Troubleshooting and Development
  ChatGPT project at milestones and before pausing for input. Keep raw logs and
  investigation notes out of the repository.

## Environment configuration and limitations

| Component | Verified configuration |
| --- | --- |
| Linux x86-64 | `/workspace/RecompileX-main` tracks `origin/main`. Git 2.56.1, Python 3.12.14, GNU C++ 14.2.0. |
| Build tools | `source /workspace/RecompileX-venv/bin/activate` enables CMake and CTest 3.31.10 and Ninja 1.13.2. |
| Release builds | `/workspace/RecompileX-build-relinker` uses `ANYPS5_RELINKER_ONLY=ON`. `/workspace/RecompileX-build-rx` builds standalone `core/recompiler`. Both enable `BUILD_TESTING`. |
| Local cross tools | Clang, LLD and LLVM objcopy 19.1.7 and Unicorn 2.1.4 under `/workspace/RecompileX-llvm19`. The synthetic probe is local to this workspace. |
| Hardware | No iPhone, Xcode signing environment, `/dev/dri` or standard Vulkan explicit-layer directory available. Full application and GPU validation remain open. |

## Repository checkout results

The initial `work` checkout had uninitialized submodules. A separate clean clone
of `main` matched `2cc094a709` with 59,297 reachable commits and non-shallow history.
The separate checkout preserves the original worktree.

| Warning or condition | Significance and resolution |
| --- | --- |
| Sandbox proxy connection failed | Approved Cloud network access restored Git and pull request reads. |
| HTTP 403 interrupted the first recursive update after a Cairo retry | The updated policy allows `gitlab.freedesktop.org` and `chromium.googlesource.com`. The retry checked out Cairo `3909090108`, Pixman `37216a3283` and libyuv `10592b60c0`. |
| Shallow submodule histories | All 41 top-level and 10 initialized nested checkouts match their parent gitlinks. Older revisions may need another fetch. |
| QuickJS skipped `test262` | The nested module specifies `update = none`. A separate bare fetch verified commit `5ef1e5723b`. The optional suite stays uninitialized in the source tree. |
| pip disabled its unwritable cache and initially found no CMake distribution | Installation succeeded without caching through the approved proxy. |

## Completed work and relevant commit references

The initial status file reached GitHub in `87801e10fc` with zero push workflow
runs. This milestone tests that revision. The refreshed `boykopovar/AnyPS5`
comparison used `71b18306c5` and merge base `c8c96b4f74` (38 fork-only commits,
1,599 upstream-only). The review integrated no upstream changes.

### Upstream review

| Area | Findings and relevance |
| --- | --- |
| Guest reservations | `ba6ed5ed0c` validates the requested alignment separately from page alignment for fixed reservations. `59dc445eaa` tests protection and advice boundaries. Check these cases inside the reduced Apple arena from fork commit `6dc2d2a6c1`. |
| Apple memory tests | `93d9baef14` checks that unmapping keeps a page reserved. `2d46994a99` inspects host permissions after fixed remapping. `326fe5162d` checks guest thread stack placement. These macOS checks are candidates for device validation. |
| Platform limits | `0c8c74bee6` caches a direct-memory mapping under `__linux__`. The upstream GuestArena changes address Windows mappings. Neither resolves the iPhone address-space limit. |
| Mach-O | `ef3333b966` lets import auditing tolerate missing weak dependencies. Required imports still need resolution. An isolated upstream regression test failed on the fork and passed with the upstream audit tool. The upstream delta contains no changes under `tools/ios` or `core/recompiler`. |
| Recompilation | `fc37faebf0` allocates instruction bitmaps lazily, `4781cfa406` checks executable ranges and `4c1ed9c6f7` batches call-site resolution. Evaluate peak memory and translation equivalence before adapting these relinker ideas to `rx`. |

## Architectural decisions and rationale

Retain the [C++ backend](RECOMPILER.md) as the reference for guest registers,
stack effects and library bridges. The [existing iOS path](IOS.md) converts on
a host and loads a packaged library through `RxPlayer`. A local compiler on the
phone must also satisfy the device's signing and loading requirements.

Compare an LLVM IR emitter and direct ARM64 generation against that reference.
LLVM can handle register allocation and object generation. A direct emitter could
reduce tool dependencies but must implement instruction selection, relocations
and ABI handling. Measure memory, time and correctness before selecting a backend.

## Local validation and test results

### Relinker

The Release build completed all 414 steps. The executable reported
`relinker 87801e10fc`. CMake omitted the unsupported optional
`-fzero-init-padding-bits=all` flag. GCC emitted four diagnostics during
compilation. They concern deallocation in `MacOsCodeSignature.cpp`, ignored
attributes in `InputCommandFile.hpp` and possible write overflows in
`Amd64OnlyConverterTests.cpp` and `ControlFlowGraphTests.cpp`. They remain
uninvestigated.

Run `ctest --test-dir /workspace/RecompileX-build-relinker -j2 --output-on-failure`
after activating the build tools. The first run passed 1,265 of 1,270
tests in 318 seconds with zero skips. All 287 tests registered under
`core/relinker` passed, including `macos_output` and `macos_code_signature`.

Two environment-dependent tests passed on retry, bringing the total with
a passing result to 1,267. `nid_database_cache` needed loopback access for
its temporary HTTP server. `frame_capture_minimize_replay` timed out twice
at 20 seconds waiting for process groups to disappear. It passed in 3.88
seconds under a local Linux child subreaper that collects orphaned processes.
The wrapper is `/workspace/RecompileX-build-relinker/ctest_subreaper.py`.

Three tooling tests failed again in isolation from the parallel run.

- `subprocess_encoding` found six calls using locale-dependent decoding in
  `tools/ios/convert_game.py` (81, 104, 120, 126, 136) and `tools/rx_bridges.py` (462).
- `conventions_git_errors` and `tool_script_modes` both expect executable
  mode 100755 for `tools/rx_bridges.py`. Git records 100644.

### Standalone recompiler

The build succeeded with CMake deprecation warnings from Zydis and Zycore.
Doxygen was unnecessary for the test targets. LLVM objcopy fixed the unwind
test after GNU objcopy
rejected `--strip-sections`. The Release rerun passed 8 of 10 tests.
`rx_bridge` and `rx_bridge_image` each segfaulted on isolated
`rx_bridge_variadic` and `rx_bridge_forward` cases. The other six cases
passed individually in both executables. Recompiling only the test host
`BridgeHost.cpp` at `-O0` yielded 3,200 passing trials per executable.
`-O3 -fno-strict-aliasing` still crashed. The standard Release failures remain
open. No evidence connects them to the reported game crash.

### ARM64 Mach-O experiment

Run `bash /workspace/RecompileX-probe/run.sh` in this workspace. The input is
a synthetic unsigned 64-bit addition compiled to x86-64 `lea` and `ret`.
`rx` translated both instructions without traps. Four iOS 18 dylibs used the
generated C++ function, its saved LLVM IR, a handwritten IR equivalent and
a handwritten ARM64 equivalent. The last two are single-function prototypes.
The generated C++ and its saved IR produced identical seven-instruction bodies.

LLD applied ad hoc signatures. All four images had 16 KiB-aligned segments and
all nine SHA-256 code slots per image verified. Unicorn executed the ARM64
function from each image. Each matched the native x86-64 sum and expected
guest stack advance on 25 boundary pairs and 1,000 deterministic random pairs.
This exercise used Linux cross-compilation and CPU emulation. Device trust,
dyld loading, native execution and fully offline conversion remain unverified.

### Pre-existing convention errors

`python3 tools/check_conventions.py` compares with `upstream/main`. These ten
findings predate the status file. Locations refer to the tested revision.
The status update passed the comparison with `origin/main` and reproduced
the same ten findings against upstream.

| Location | Rule | Finding |
| --- | --- | --- |
| `core/libs/prx/libSceAgcDriver/Execution/src/VulkanDevice.cpp:1662` | env-reference | Missing environment row for `ANYPS5_VULKAN_LIBRARY` |
| `core/libs/prx/libc/include/PortableSse.hpp:16` | extension | `__attribute__` |
| `core/libs/prx/libc/include/PortableSse.hpp:18` | extension | `__attribute__` |
| `core/libs/prx/libc/src/FloatBuiltins.cpp:295` | extension | `#pragma` |
| `core/libs/prx/libc/src/FloatBuiltins.cpp:311` | extension | `#pragma` |
| `core/recompiler/CMakeLists.txt:114` | system-dependency | `find_program(RX_OBJCOPY ...)` |
| `core/recompiler/launcher/Launcher.cpp:5` | extension | `__attribute__` |
| `core/recompiler/tests/Differential.cpp:15` | extension | `__attribute__` |
| `docs/dev/debt/changes/ios-libyuv-neon.md:3` | debt-file | Checker expects `docs/dev/debt/libs.md` |
| `docs/dev/debt/changes/rx-guest-function-pointers.md:3` | debt-file | Checker expects `docs/dev/TechnicalDebt.md` |

## Known issues and outstanding tasks

1. Reproduce the reported crash using the forthcoming evidence. Keep the
   independent Release bridge failures tracked separately.
2. Verify the signing and execution path on a provisioned iPhone with a
   synthetic function before expanding translation coverage.
3. Validate guest arena bounds, remapping permissions and stack placement on
   Apple hardware. Follow [AGENTS.md](../../AGENTS.md) and [BUILD.md](BUILD.md)
   for change-specific tests, including paired GPU validation where applicable.

## Pending user decisions and authorizations

- Awaiting Dreaming Sarah evidence and implementation instructions.
- Routine validated fast-forward pushes to `icbto09/RecompileX` main are
  authorized. Include `[skip ci]` and review triggers before each push.
  Preserve published history. CI builds require separate explicit authorization.
- Keep game files, credentials, secrets and private transcripts out of GitHub.
