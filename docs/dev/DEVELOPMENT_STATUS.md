# RecompileX development status

**2026-12-14 · Former hosted custom-build integration removed; third-party macOS runner research documented · published as `f702b861b1325d908fce331187107dcfbfdc8683` · no provider or CI build started**

## Current development objectives

- Rebuild the iOS libraries with the guest-aware formatting fix, then verify Dreaming Sarah on iPhone. The latest device run stops in guest vsnprintf.
- Preserve the native C++ backend while investigating LLVM IR and direct ARM64 generation; prove local Mach-O generation, signing, loading and execution on iPhone.
- Keep GitHub as the source and management platform; preserve manual GitHub-hosted macOS runner choices and investigate connected third-party macOS runners.
- Keep this document current for Codex and the Game Troubleshooting and Development ChatGPT project. Keep raw logs and investigation notes out of the repository.

### Progress against the shared task list

The project publishes routine instructions in [Development tasks](DEVELOPMENT_TASKS.md). The latest task file was read before this investigation.

| Task | Progress |
| --- | --- |
| Retire hosted custom-build integration | Provider configuration, submission workflow, metadata-only root package manifest, ignore rules and provider-specific docs have been removed. Shared native build scripts and existing GitHub build workflows are preserved. |
| Third-party macOS providers | WarpBuild is the primary candidate; current provider labels, Xcode images, hardware and personal-repository support remain unverified because the official pages are blocked by this environment's network allowlist. Bitrise Build Hub's personal-account support and pool-label model are documented. Codemagic is recorded as an independent option. Unconfigured choices remain unavailable. |
| Selectable GitHub-hosted macOS runners | Both manual workflows retain macos-15, macos-26, macos-15-intel and macos-26-intel; macos-15 remains the default. Actual macOS/Xcode jobs remain unverified. |
| P0 ARM64 guest va_list formatting crash | Explicit guest formatting and scanning paths read the PS5 SysV argument record. Mixed register/stack tests pass locally. Rebuild the iOS libraries and retest on device. |
| Dreaming Sarah retest | The latest device report confirms initial arena correction, first direct mapping, guest startup and save-data search. Device retest of the vsnprintf correction is pending. |
| RxProbe unsigned IPA | Shared native packaging path remains in GitHub Actions and produces an unsigned IPA artifact; the actual hosted build and device install require user-initiated validation. |

## Environment configuration and limitations

| Component | Verified configuration |
| --- | --- |
| Linux x86-64 | /workspace/RecompileX-main tracks origin/main. Git, Python, CMake, Ninja and local LLVM toolchains are available as recorded below. |
| macOS workflow builds | This workspace is Linux and has no Xcode or Apple SDK. Workflow parsing and synthetic setup checks do not verify hosted macOS builds. No workflow was dispatched. |
| Third-party provider docs | Network policy blocks the supplied WarpBuild, Bitrise and Codemagic documentation hosts from this shell. Bitrise and Codemagic facts below were checked from their official public GitHub documentation sources. WarpBuild product details need a documentation access path or account confirmation. |
| Provider accounts | No WarpBuild, Bitrise Build Hub or Codemagic account/app/pool was connected or configured here. No service was purchased and no credential was requested. |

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

### Provider retirement and replacement investigation

Removed the retired provider's account/project metadata, custom build
profiles, ignore rules, standalone Linux submission workflow and its root-only
package manifest and documentation. The independent input-mapper manifest
remains. Shared native scripts, GitHub-hosted iOS workflows, runner choices,
unsigned IPA packaging and artifact upload steps remain intact. No application
source or unrelated build workflow was changed.

Research summary and remaining provider prerequisites are in
[IOS.md](IOS.md). WarpBuild remains the primary provider candidate, but its
current labels, Xcode image, hardware and personal-repository compatibility
could not be verified because this environment blocks the official provider
hosts. Bitrise Build Hub supports personal-account pools, but a GitHub App
installation scoped to this repository and an actual pool are prerequisites;
its labels depend on that pool. Codemagic is an independent alternative and
requires a separate GitHub App/project integration. No third-party provider
is currently selectable because its connection and image have not been verified.
Local validation passed. The changes were published directly to main in
`f702b861b1325d908fce331187107dcfbfdc8683` with `[skip ci]`. The GitHub
branch API confirms that main points to this commit. The Actions API shows no
run for this commit and no queued or in-progress jobs. No build was started.

### Manual RxProbe build workflow

The next supplied run at `84e99bb01d` completed the Xcode build successfully.
Packaging then failed because Apple lipo treated the executable path after
`-verify_arch arm64` as another architecture name. The corrected command is
`xcrun lipo "$app/RxProbe" -verify_arch arm64`. Local LLVM lipo verification
accepted a synthetic ARM64 Mach-O and rejected an x86-64 requirement for that
same image. Workflow YAML and shell syntax passed. The convention check passed
against main and reproduced the ten existing upstream findings.
Successful IPA packaging and physical-device execution remain unverified.

Run `49241720741` on `40082a31bb` was cancelled while queued. The corrected
workflow has not produced an IPA. Another manual run requires explicit user request.

The manual run at `8d2b43ec88` exited 65 while linking RxProbe. Xcode wrote
`libprobe_image.a` under the runner's temporary directory because the workflow
overrode `CONFIGURATION_BUILD_DIR`. CMake's linker command expected the archive
in `build-rx-probe/Release-iphoneos`. Removing the override lets Xcode use
the generated project paths. Packaging now reads `RxProbe.app` from that same
directory. Two integer narrowing warnings in `Probe.cpp` were nonfatal.

GitHub's Actions API also reports that user-started run `49346825118` on
`98a06ddefaf3` ended with its job cancelled and no artifact. The API exposed no
job logs or cancellation reason, so this run does not establish whether another
provider would reduce the queue delay. No run was started by this investigation.

Local checks verified the manual trigger, shell syntax and agreement with
the linker path in the log. A synthetic app fixture passed ZIP integrity
and layout checks using Linux copy tools. The Apple metadata and architecture
checks and device run needed Apple hardware at that milestone.

The workflow **RxProbe unsigned IPA** uses only `workflow_dispatch` and offers
the supported GitHub-hosted runner choices, defaulting to `macos-15`. It
configures `tools/ios/probe` with Xcode for ARM64 and iOS 18, disables code
signing, builds the Release app and checks its executable, architecture and
bundle metadata before packaging `Payload/RxProbe.app`. It uploads only
`RxProbe-unsigned.ipa` as the `RxProbe-unsigned` artifact for 14 days.
Repository permissions are limited to reading contents.

After explicit authorization for a build, select this workflow in GitHub Actions,
choose the desired branch and runner, and use **Run workflow**. Download the
artifact and sign the app through the intended device installation method
before testing. Publishing the workflow uses `[skip ci]`. Its trigger and the
existing push workflow triggers were reviewed. Local validation covered YAML,
shell syntax, a Release host build and generation of a synthetic dylib. An
Apple runner and physical iPhone are required to verify the IPA and device
execution.

### Selectable macOS build runners

Both `.github/workflows/ios-libs.yml` and `.github/workflows/rx-probe.yml`
now expose `macos-15`, `macos-26`, `macos-15-intel` and `macos-26-intel` as
manual dispatch choices. `macos-15` remains the default. Existing iOS libraries
inputs, artifact names, IPA packaging and `workflow_dispatch`-only triggers are
preserved. No MacinCloud option is exposed while its plan and runner
configuration remain unconfirmed.

GitHub's current [standard hosted runner table](https://github.com/github/docs/blob/main/data/reusables/actions/supported-github-runners.md)
lists these labels for public and private repositories. Its current profiles
are Apple Silicon M1 ARM64 with 3 vCPU and 7 GB RAM, and Intel x86-64 with 4
vCPU and 14 GB RAM. The runner setup verifies the selected label against the
observed host architecture, reports the selected Xcode and iPhoneOS SDK, and
exports the fixed ARM64 / iOS 18.0 target. Host tools are built natively;
target architecture does not follow the host.

FFmpeg and ccache keys now include a host/toolchain fingerprint covering the
runner label and architecture, macOS build, Xcode build, iOS SDK, Clang, CMake
and Homebrew tool versions. Dependency inputs include recursive submodule
revisions and FFmpeg's patch, triplet, build script and packaging script.
`docs/dev/IOS.md` describes the options, host/target distinction and selection
procedure.

Both workflows previously used a same-ref concurrency group with
`cancel-in-progress: true`. GitHub can cancel a running job when another run
enters that group, so this setting could explain a cancellation. The API
history shows canceled runs but does not attribute the cancellation source.
These groups were removed; manually started runs can now overlap and consume
separate runners.

Local checks parsed both workflow files and asserted the manual triggers, all
four choices, `macos-15` default and absence of concurrency groups. Embedded
workflow scripts and `prepare-hosted-runner.sh` passed `bash -n`. A synthetic
setup harness exercised ARM64 and Intel host detection, the fixed ARM64/iOS
18.0 target and rejection of a label/architecture mismatch. The required
`python3 tools/check_conventions.py --base origin/main` passed. Its default
upstream comparison still reports the ten documented pre-existing errors;
there were no additional findings. `git diff --check` passed. `actionlint` is
not installed in this workspace; YAML syntax and the workflow input/trigger
contract were checked with PyYAML and explicit assertions.

These checks do not execute Xcode, configure against an Apple SDK, or build on
macOS. The four hosted labels' actual end-to-end iOS builds remain unverified
until a user starts the manual workflows. Implementation commit
`51649edf77` was pushed to main with `[skip ci]`. The edited workflow files
remain manual-dispatch-only; the repository-wide push trigger review was
completed before publication. No CI workflow was started.



The previous publications were `87801e10fc` (environment) and `1b5f933486`
(relinker and host experiments). This main update includes the following
changes, each marked `[skip ci]`. No Apple build or device run is implied.

| Commit | Scope |
| --- | --- |
| `53df6335d5` | Apple arena sharing, direct memory errors, diagnostics and regression tests |
| `f3f0c238e1` | Native variadic reference for the optimized bridge tests |
| `6f61c23308` | Standalone [iOS probe](../../tools/ios/probe) and host generator |
| `0415fed687` | Largest host mapping bounds at Apple arena startup |

### P0 guest va_list fix

The explicit guest formatting and scanning changes and synthetic SysV argument
fixture are validated locally and published in `6790659f1571bd0b8f0eb859b79eb5dccfd6511e`
with `[skip ci]`. Physical iPhone verification remains pending.

### Dreaming Sarah investigation

RxPlayer entered guest execution. Thread 11 aborted with `EXC_CRASH/SIGABRT`
after an uncaught `std::runtime_error` from `Arena::Claim`. The stack and
source trace the call through `sceKernelMapDirectMemory`, `DoMapDirect`,
`MapAligned`, `MapPlaced`, `GuestArenaAllocate` and `AllocateAtOrAbove(0, …)`.
The physical range passed validation and the hold succeeded. On this path
a non-null hint would use `AllocateFromHint` and a fixed mapping would skip
this search. Placement ran out of candidates before `ArenaCommit`.

The usual Apple search starts at 8 GiB and ends at or below 1,008 GiB.
It excludes host mappings and the interval from 32 GiB minus 16 KiB to
64 GiB. When reservation stopped early, `6dc2d2a6c1` split the address
interval at its midpoint, rounded down to a GiB. A low guard could leave
every successful reservation above that cutoff. The report gives a 385 GiB
guard size without its position. Abort-time register values do not establish
the original length or alignment. The duplicate SDL warnings do not explain
the observed allocator exception.

The next physical-device report confirms the arena correction progressed past
the original failure: the host ceiling was 512 GiB, the largest reported host
mapping was 64–448 GiB, 64 GiB was reserved and 32 GiB retained. The first
direct mapping at `0x7000000000` succeeded with length and alignment `0x10000`.
Guest thread startup and save data directory search also succeeded. The new
failure is `EXC_BAD_ACCESS` / `SIGBUS`, `KERN_PROTECTION_FAILURE` at
`0x0000003000000010` on thread 11, with
`__vfprintf → _vsnprintf → FormatBounded → rx::Bridge<&vsnprintf_nid_postfix>`.

### P0 ARM64 va_list formatting crash

The crash stack reaches the explicit guest `vsnprintf_nid_postfix` API. The
guest `VaList` in `SceTypes.hpp` is the packed 24-byte x86-64 System V record:
`gp_offset`, `fp_offset`, `overflow_arg_area` and `reg_save_area`. Apple ARM64
uses a different native `std::va_list` representation. Before this change the
non-Windows explicit `vsnprintf` path cast the guest record to
`std::va_list*`, then called `std::vsnprintf`; that mismatched interpretation
accounts for the invalid host read at the reported address.

The explicit guest `vasprintf`, `vfprintf`, `vprintf`, `vsprintf`, `vsnprintf`
and `vfscanf` paths now use the existing guest-aware `FormatWindows` parser or
`FormatArguments` scanner. `vfscanf` retains `FileStream` open, mode, status and
directory-read-error handling while using the guest argument reader for both
narrow and wide conversions. Bounded formatting translates formatter size
overflow to `-1` and `EOVERFLOW`.

The new regression test builds a synthetic PS5 `VaList` directly, without
copying a host `va_list`. It covers integer, string and pointer arguments,
floating-point values, dynamic width and precision, exhaustion of the five
available general-register argument slots and overflow stack arguments, mixed
types, and the guarantee that the
input guest record is not mutated. Native variadic wrappers remain separate
from the explicit guest `VaList` entry points. Their host lists are only
converted by `GuestVaListFromHost` on x86-64 and Windows; on Apple ARM64 that
helper rejects conversion instead of reading one ABI as another. Some native
wrappers that need guest-only format extensions therefore remain unsupported
on Apple ARM64.

The audit found no other direct `reinterpret_cast<std::va_list*>` of an
explicit guest record in the local libc source. The guarded host-to-guest
helper is also used by native variadic wrappers in `Formatting.cpp`,
`FormattingWide.cpp`, `ScanningWide.cpp`, `AllocatingStrings.cpp`, `Syslog.cpp`
and `Errors.cpp`; these paths were not changed to reinterpret guest data as
native data. Upstream PR #19434 is a separate integration risk: its proposed
`vsnprintf`/`vsprintf` forwarders cast a native variadic list to `VaList*`.
Do not integrate those wrappers unchanged on Apple ARM64.

This patch addresses the crash path identified in the device trace. It does
not establish that every Apple native variadic wrapper supports guest-only
format extensions, nor has it been rebuilt for iOS or retested on the phone.

### Upstream review

Compared the fork at `1b5f933486` with `boykopovar/AnyPS5` at `84f71009d2`
from merge base `c8c96b4f74` (39 fork-only and 1,635 upstream-only commits).
The pre-change export overlap scan covered 1,022 upstream PRs and zero fork
PRs. Upstream #18112 and #18190 mirror exports and #28301 concerns named
mapping slots. The fork branch check reported no overlap. The optional
whole-fork comparison against upstream could not resolve 290 PR comparisons.
Review of all 31 flagged patches touching these memory files found two
changes to `DoMapDirect`. #24034 rechecks fixed target pins and #28264
validates mapper targets. Neither changes the Apple reservation split.
No upstream merge, rebase or PR was performed.

| Area | Findings and relevance |
| --- | --- |
| Guest reservations | `ba6ed5ed0c` validates the requested alignment separately from page alignment for fixed reservations. `59dc445eaa` tests protection and advice boundaries. Check these cases inside the reduced Apple arena from fork commit `6dc2d2a6c1`. |
| Apple memory tests | `93d9baef14` checks that unmapping keeps a page reserved. `2d46994a99` inspects host permissions after fixed remapping. `326fe5162d` checks guest thread stack placement. These macOS checks are candidates for device validation. |
| Platform limits | `0c8c74bee6` caches a direct-memory mapping under `__linux__`. The upstream GuestArena changes address Windows mappings. Neither resolves the iPhone address-space limit. |
| Mach-O | `ef3333b966` lets import auditing tolerate missing weak dependencies. Required imports still need resolution. An isolated upstream regression test failed on the fork and passed with the upstream audit tool. The upstream delta contains no changes under `tools/ios` or `core/recompiler`. |
| Recompilation | `fc37faebf0` allocates instruction bitmaps lazily, `4781cfa406` checks executable ranges and `4c1ed9c6f7` batches call-site resolution. Evaluate peak memory and translation equivalence before adapting these relinker ideas to `rx`. |

## Architectural decisions and rationale

On an early Apple reservation limit, split the pages actually reserved,
keeping the lower half rounded up to a page and returning the upper half to
the host. Split host ranges around the system interval so the occupied ranges
stay disjoint. For non-fixed direct maps, translate placement ENOMEM into
`SCE_KERNEL_ERROR_ENOMEM` without changing the caller's pointer. Fixed
mappings and unrelated exceptions keep their prior handling. A returned error
alone would still leave the game without the requested mapping.

Explicit guest `v*` formatting and scanning APIs consume the guest's packed
SysV `VaList` through the guest-aware parser. Native variadic wrappers remain
separate; the host-to-guest conversion helper remains guarded to x86-64 and
Windows rather than interpreting Apple ARM64 storage as SysV.

Retain the [C++ backend](RECOMPILER.md) as the reference for guest registers,
stack effects and library bridges. The [existing iOS path](IOS.md) converts on
a host and loads a packaged library through `RxPlayer`. A local compiler on the
phone must also satisfy the device's signing and loading requirements.

Compare an LLVM IR emitter and direct ARM64 generation against that reference.
LLVM can handle register allocation and object generation. A direct emitter could
reduce tool dependencies but must implement instruction selection, relocations
and ABI handling. Measure memory, time and correctness before selecting a backend.

Keep GitHub as the source of truth and existing GitHub-hosted workflows as the available iOS build path. Add no third-party runner label before its account integration, personal-repository access, actual runner label, architecture, Xcode/SDK image, and installed tools are confirmed. GitHub dispatch choice lists cannot hide choices dynamically, so an unconfigured provider is omitted rather than offered as an unusable option.

Keep the existing unsigned IPA package and artifact upload steps. Build tools run natively for the selected host architecture, while CMake and Xcode target iOS ARM64 at deployment target 18.0. Do not assume a provider image includes Homebrew, CMake, Ninja or the other tools expected by the build scripts.

Evaluate Bitrise Build Hub as the secondary hosted GitHub Actions runner path after a personal-account GitHub App install scoped to this repository and a pool is created. Evaluate Codemagic separately as an independent manual build service; do not add app dependencies for it.

## Local validation and test results

### Third-party runner provider research

- The WarpBuild docs URLs supplied for start, macOS runners and general docs could not be fetched from this environment because its network allowlist blocks those hosts. The current runner labels, Xcode versions/images, hardware profile and compatibility with this personal GitHub repository therefore remain unverified. Do not expose or route a workflow to WarpBuild until verified.
- Official Bitrise Build Hub documentation in the public bitrise-io/docs repository confirms personal GitHub account support, direct one-repository pools, required GitHub App authorization on non-Enterprise plans, and pool-defined labels. Its examples use a pool label such as bitrise-runner-<pool-name> with image:xcode-26. Docs describe M4 Pro Apple Silicon and an image updated to current Xcode soon after Apple releases. The account-specific pool's exact machine, Xcode build, toolset, labels and capacity remain unverified.
- Official Codemagic documentation in the public codemagic-ci-cd/codemagic-docs repository describes a separate GitHub-connected CI provider, manual UI builds, mac_mini_m2 and mac_mini_m4 types, Xcode 27.2, and 294-GB disk configurations. M4 and selected newer machine types require billing enabled. No account, billing change, or pipeline configuration was made.
- GitHub workflow_dispatch choice inputs cannot dynamically hide provider options. Keeping the existing dropdowns unchanged is the only way to ensure no unconfigured third-party label is offered. Once connected and verified, add explicit provider inputs behind repository configuration gates, preserve the macos-15 GitHub default, and retain manual-only execution.
- Existing RxProbe and iOS library workflows, native scripts, unsigned IPA behavior, artifact names and retention are preserved. No application source was modified.
- `git diff --check` passed. PyYAML parsed both preserved iOS workflows; contract checks confirmed `workflow_dispatch` is their only trigger, the four original runner choices and `macos-15` default are intact, and artifact names/paths are unchanged. `bash -n` passed for the shared RxProbe build, runner setup, player packaging, host-tools and FFmpeg scripts.
- `python3 tools/check_conventions.py --base origin/main` passed. The required default upstream comparison still reports exactly the ten pre-existing findings listed below; it introduced no new convention issue. No build, provider account setup, subscription or workflow dispatch was performed.

### Guest formatting and scanning

- Rebuilt `guest_formatting_tests`, `guest_stdio_variadic_tests`,
  `guest_wide_formatting_tests`, `guest_wide_stream_scan_tests` and
  `guest_scan_count_tests` in `/workspace/rx-full`. Six focused CTests passed:
  `guest_formatting`, `guest_sprintf_s_constraints`, `guest_stdio_variadic`,
  `guest_wide_formatting`, `guest_wide_stream_scan` and `guest_scan_count`.
- The guest allocating strings target rebuilt, but its CTest stops before the
  formatting case: the sandbox denies `process_vm_writev` with `EPERM`. A prior
  retry outside the sandbox returned `ENOSYS`. This environment limitation is
  separate from the formatter changes.
- `python3 tools/check_conventions.py --base origin/main` passed. The required
  default comparison still reports only the ten separately recorded
  pre-existing upstream convention errors.
- `python3 tools/pr_overlap.py --names vsnprintf_nid_postfix
  vfprintf_nid_postfix vasprintf_nid_postfix vprintf_nid_postfix
  vsprintf_nid_postfix vfscanf_nid_postfix` searched 1,013 open upstream PRs.
  It found the `vsnprintf`/`vsprintf` export forwarders in PR #19434; the
  native-list casts in that proposal are unsafe on Apple ARM64 as described
  above. No other matching export proposals were reported.
- `git diff --check` passed. No CI workflow was dispatched and no game files
  were uploaded.

### Guest memory

- A local Linux harness ran both versions of the Apple allocator with simulated
  Mach calls. It assumed a guard from 8 to 393 GiB, a 512 GiB host ceiling and
  a synthetic 4 MiB request aligned to 64 KiB. The old 260 GiB cutoff returned
  all 119 GiB and reproduced the exception. The revised 452.5 GiB cutoff kept
  59.5 GiB and placed the request at 393 GiB. A sealed hint also succeeded.
- All eight selected Release CTests passed in `rx-full`, covering guest
  addresses, direct memory for app, low memory, guest memory, maps scanning,
  fixed anonymous mappings, fixed reservations and executable mappings.
  New tests cover sparse reservations and page rounding. Two gaps with
  `0x7fc000` free bytes and a largest aligned span of `0x3fc000` rejected
  a `0x400000` request with both null and non-null hints. Both preserved
  the output pointer. Freeing one adjacent 16 KiB page allowed the same
  null-hint request to succeed, unmap and release.
- Expanded validation using `tools/select_tests.py targets` in the full
  Release configuration passed 20 of 22 checks including the eight above.
  I stopped the unrelated all-target build during glslang compilation and
  built the selected targets. The full product build remains unverified.
  Both failures reproduced with the previous revision's code.
  - `public_headers` counts both conditional declarations of
    `__truncdfhf2_nid_postfix` at `libSceLibcInternal/include/Api.hpp`
    lines 100 and 102. Auditing an archive of `1b5f933486` gave the same error.
  - `guest_kernel_app_archive_mmap` stopped at `process_vm_readv` with
    EPERM. A retry outside the sandbox returned ENOSYS. Relinking the
    two affected libraries with the baseline arena and direct memory
    sources reproduced EPERM under the sandbox. This test needs a Linux
    host that supports the call.
- These tests exercise virtual placement. The actual device's guard bounds,
  fragmentation and available contiguous space still need measurement.

### Relinker (previous milestone, full suite not rerun for this update)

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
test after GNU objcopy rejected `--strip-sections`. The prior 8/10 Release
run failed in `rx_bridge` and `rx_bridge_image` on variadic and forwarding
cases. Both crashes reproduced independently. The native reference treated a
host `va_list` as guest storage. Optimized GCC omitted register saves that
reader needed. The reference now consumes arguments with `va_arg` and uses
matching integer widths. Guest implementation and optimization stayed intact.

All 10 Release tests passed in `RecompileX-build-rx`. Both bridge tests
also passed three consecutive reruns each. No evidence links these test
crashes to the player abort.

### Earlier host-generated ARM64 comparison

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

### Synthetic on-device experiment

The shared generator emits an ARM64 iOS 18 dylib exporting `_rx_probe`.
It uses the relinker's ad hoc signer. On Linux, `probe_host` generated a
constant 42. LLVM inspected the export and instructions. A separate local
harness exercised 1, 42, 32767, 32768 and 65535. All nine SHA-256 slots
verified per image and Unicorn returned each input. Both `macos_output`
and `macos_code_signature` passed again. GCC repeated the existing signer
warning. UIKit compilation and iOS loading remain untested.

On a Mac with Xcode, configure the standalone app from the checkout.

```sh
cmake -S tools/ios/probe -B ../rx-probe-ios -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=18.0
open ../rx-probe-ios/RxProbe.xcodeproj
```

Select the RxProbe scheme, unique bundle ID and development team. Sign and
install the app on a physical iPhone. Disconnect the debugger, launch offline
and tap **Run on-device probe**. Each tap chooses a random nonzero 16-bit
value and generates and signs the library on the phone before calling
`dlopen`, `dlsym` and the function. Record the expected and returned values
or the first failure. Relaunch after termination to see the last saved
stage in `Documents/last-stage.txt`. Ad hoc signing does not grant permission
to load code. A policy denial is a separate result from a generation failure.

### Pre-existing convention errors

`python3 tools/check_conventions.py` compares with `upstream/main`. These ten
findings predate the status file. Locations refer to the tested revision.
The changes passed the comparison against `1b5f933486`. The default check
still exits 1 with the same ten findings against upstream.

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

1. Rebuild the iOS libraries including libc and libkernel from the published
   revision and run the same local game and player configuration. Capture the
   guest arena startup lines, first direct mapping result and any exhaustion
   line from the device console. Compare host limits, reservations, returned
   bytes, retained bounds, effective alignment, hint, free bytes and largest
   aligned gap; check how far guest execution proceeds.
2. A user must initiate the manual RxProbe IPA workflow, then verify the
   artifact, signing, loading and execution on an iPhone independently of
   RxPlayer.
3. The three earlier tooling failures and ten convention errors remain
   separate. No unrelated cleanup or GPU changes were made.
4. The Release bridge test crashes were investigated independently. All ten
   Release recompiler tests now pass; the two bridge tests passed three
   consecutive reruns. They are not implicated by the player crash.
5. The hosted macOS runner choices have not been exercised by actual Xcode
   builds. The runner dropdown still defaults to macos-15; user-started
   workflow_dispatch runs are required for end-to-end verification.
6. WarpBuild runner labels, Xcode/macOS images, hardware specifications and
   personal GitHub repository compatibility remain unverified because the
   current official docs host is blocked by this workspace's network policy.
   Bitrise requires an authorized GitHub App connection and a created pool
   before its runner labels and exact image can be used. Third-party runner
   options are not exposed until those details are available.
7. Codemagic remains a separate, unconfigured manual provider candidate.
   Account connection, machine availability, billing requirements and
   end-to-end native workflow execution have not been verified.

## Pending user decisions and authorizations

- The next iPhone test needs the rebuilt libc and libkernel from the published
  revision. Provide sanitized diagnostics and progress, plus a redacted crash
  stack if termination recurs. Keep game data local. For the separate probe,
  initiate the manual workflow and report the OS version and last recorded
  stage or matching result.
- Routine validated fast-forward pushes to icbto09/RecompileX main are
  authorized. Include [skip ci] and review triggers before each push.
  Preserve published history. CI builds require separate explicit
  authorization.
- To validate an actual hosted build, initiate the requested iOS libraries
  or RxProbe unsigned IPA workflow from Actions and select a GitHub-hosted
  runner. Third-party builds require the provider to be connected and explicit
  authorization for a manual build. No workflow was started for this update.
- For WarpBuild activation, access to the current official docs or account
  details is needed to verify exact runner labels, Xcode image/version,
  hardware and personal-repository compatibility. For Bitrise, install its
  GitHub App on the personal account with access limited to this repository,
  then create a machine pool. For Codemagic, connect its GitHub App to this
  repository and review machine/billing availability before deciding whether
  to add a separate manual pipeline. No credentials should be sent in chat.
- Keep game files, credentials, secrets and private transcripts out of GitHub.
