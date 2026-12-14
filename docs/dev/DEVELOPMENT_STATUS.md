# RecompileX development status

**2026-12-14 · GitHub Actions Linux EAS submission workflow implemented and locally validated · implementation `eb9c0d50c8` · no workflow or provider build started**

## Current development objectives

- Rebuild the iOS libraries with the guest-aware formatting fix, then verify
  Dreaming Sarah on iPhone. The first direct mapping and guest startup now
  succeed; the latest device run stops in guest `vsnprintf`.
- Allow the user to choose a supported GitHub-hosted macOS runner for the
  manual iOS libraries and RxProbe workflows while keeping the iOS target ARM64.
- Submit the Expo EAS RxProbe build from a user-dispatched Ubuntu workflow,
  retaining GitHub as the source and avoiding Apple signing credentials.
- Target fully offline, on-device PS5 recompilation on iPhone. First demonstrate
  generation, signing, loading and execution of a small ARM64 Mach-O on the phone.
- Keep this document current for Codex and the Game Troubleshooting and Development
  ChatGPT project at milestones and before pausing for input. Keep raw logs and
  investigation notes out of the repository.

### Progress against the shared task list

The project publishes routine instructions in [Development tasks](DEVELOPMENT_TASKS.md).
The latest task file was read from main before this investigation.

| Task | Progress |
| --- | --- |
| Expo EAS Build provider for RxProbe | Account/project and GitHub repository connection are confirmed by the user. `app.json`, minimal package metadata, the custom build profile and Expo workflow are finalized; the EAS CLI profile-only validation passed. A new GitHub Actions Linux submission workflow is implemented and locally validated below. No workflow or provider build was started. |
| GitHub Actions Linux EAS submission | Manual-only Ubuntu workflow, exact selected-revision checkout, pinned EAS CLI 28.3.1, repository `EXPO_TOKEN` secret and `--no-wait` submission are implemented. `.easignore` preserves `.gitignore` coverage and excludes game payloads, logs, credentials and generated outputs. The user must configure the secret and initiate the first run. |
| Selectable macOS workflow runners | Implemented for both manual workflows and locally validated; `macos-15` remains the default. The actual macOS/Xcode jobs have not been run. |
| P0 ARM64 guest `va_list` crash | Explicit guest formatting and scanning paths now read the PS5 SysV argument record. Mixed register/stack tests pass locally. Rebuild the iOS libraries and retest on device. |
| RxProbe unsigned IPA verification | The manual workflow now has runner selection and remains locally validated. Run `49241720741` was cancelled while queued. A new `workflow_dispatch` run requires the user to initiate it; no IPA is available. |
| Retest Dreaming Sarah | The latest device report confirms the initial arena correction, first direct mapping, guest startup and save data search. The new `vsnprintf` crash is addressed in local code; device retest is pending. |
| Verify synthetic Mach-O probe on iPhone | Host generation and emulation passed. On-device generation, signing, loading and execution remain unverified. |

## Environment configuration and limitations

| Component | Verified configuration |
| --- | --- |
| Linux x86-64 | `/workspace/RecompileX-main` tracks `origin/main`. Git 2.56.1, Python 3.12.14, GNU C++ 14.2.0. |
| Build tools | `source /workspace/RecompileX-venv/bin/activate` enables CMake and CTest 3.31.10 and Ninja 1.13.2. |
| Release builds | `/workspace/RecompileX-build-relinker` uses `ANYPS5_RELINKER_ONLY=ON`. `/workspace/RecompileX-build-rx` builds standalone `core/recompiler`. Both enable `BUILD_TESTING`. |
| Local cross tools | Clang, LLD and LLVM objcopy 19.1.7 and Unicorn 2.1.4 under `/workspace/RecompileX-llvm19`. The earlier four-way comparison is local to this workspace. |
| Memory tests | `source /workspace/rx-deps/activate` enables the isolated Linux build dependencies for `/workspace/rx-full`. The kernel denied userfaultfd access, so write tracking used byte comparisons. |
| Hardware | No iPhone, Xcode signing environment, `/dev/dri` or standard Vulkan explicit-layer directory available. Full application and GPU validation remain open. |
| macOS workflow builds | This workspace is Linux and has no Xcode or Apple SDK. Workflow parsing and synthetic setup checks do not verify a hosted macOS build. No workflow was dispatched. |
| Expo EAS | User-confirmed project owner `nw09s-team`, slug `recompilex-rxprobe`, ID `9fcba341-31d7-42bb-95c3-72108b47d805`, and GitHub repository connection. EAS CLI 28.3.1 was installed into a temporary `/tmp` npm cache; the iOS profile validated offline with `--eas-json-only`. Full project resolution was attempted without credentials and returned that an Expo user account is required. Official docs were reviewed from the public `expo/expo` source. No EAS build was dispatched. |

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

### GitHub Actions Linux submission to Expo EAS

Added `.github/workflows/eas-submit-rxprobe.yml` as a separate
`workflow_dispatch`-only workflow. It runs on `ubuntu-latest`, checks out the
exact `github.sha` selected in the dispatch form with checkout credentials
disabled, installs Node.js 22 and pinned EAS CLI 28.3.1, and verifies the CLI
version. It supplies the `EXPO_TOKEN` repository secret only to the submission
step and invokes the iOS `rxprobe-unsigned` profile with `--non-interactive`
and `--no-wait`. Expo documents that `--no-wait` returns after submission and
prints the Expo Builds URL; the workflow writes a parsed URL to the Actions
summary when available. It does not upload an IPA as a GitHub artifact.

Added `.easignore` by retaining every existing `.gitignore` rule, then adding
exclusions for `.git`, game payloads (`app0`, `Game.dylib`, `eboot.bin`, binary
and console package formats), crash/private logs, conversation transcripts,
signing credentials, and IPA/Xcode build outputs. Expo's documentation
confirms that `.easignore` replaces `.gitignore` when present, so preserving
the existing rules is required. The workflow starts from a published GitHub
revision, does not persist GitHub checkout credentials, and does not package
untracked workspace files.

Documented creation of a least-privilege Expo access token limited to
`nw09s-team`, storage as the GitHub repository secret `EXPO_TOKEN`, manual
dispatch steps and IPA retrieval in [IOS.md](IOS.md). Expo's current CI guide
recommends a successful local-terminal build before non-interactive CI; the
existing project ID, bundle identifier and unsigned profile are configured,
but this first submission remains unverified. If Expo blocks this attempt,
the user must perform its documented one-time iOS CLI bootstrap. No token was
requested or stored, and no workflow or provider build was started.

Expo documentation was checked from `expo/expo` main: CI build guide blob
`0d5939019c396bd72e79a13b1b6c2c9bfb9d2fc7`, `.easignore` guide blob
`607816d36dae07096c61f6fac49f256195e0736e`, and access-token guide from
`docs/pages/accounts/programmatic-access.mdx`. The EAS CLI package at
`expo/eas-cli` main reports version 28.3.1 and Node requirement
`^20.18.3 || >=22.0.0`; the workflow uses Node.js 22.

Local validation passed: PyYAML parsed the workflow and assertions confirmed
the sole `workflow_dispatch` trigger, `ubuntu-latest`, selected `github.sha`,
checkout credential isolation, Node 22, exact EAS CLI 28.3.1 pin, secret scope,
profile and submission flags. Every embedded shell block passed `bash -n`.
Assertions confirmed `.easignore` begins with the full current `.gitignore` and
contains game, log, transcript, credential and build-output exclusions. The
EAS CLI's installed `ignore` parser excluded 27 representative sensitive and
generated paths while retaining seven required config/source paths. Existing
GitHub workflows are unchanged. `actionlint` is not installed in this
workspace, so workflow validation used PyYAML and explicit contract checks.
The cached EAS CLI 28.3.1 validated
the iOS profile offline with `--eas-json-only` and its build help lists the
platform, profile and non-interactive options. Its pinned source defines
`wait` with `allowNo: true`, confirming `--no-wait`. Expo's current CI docs
verify its behavior and URL output. `git diff --check` and
`python3 tools/check_conventions.py --base origin/main` passed. The required
default convention check reports the same ten pre-existing upstream errors
listed below and no new findings. A fresh `npm exec` install could not reach
the npm registry through this environment's proxy (`EPERM`), so the cached
CLI was used for the local profile check. The validated implementation was
fast-forward-published to `main` in commit `eb9c0d50c8b1bb2865c92aae997553e87deb5e09`
with `[skip ci]`. GitHub's Actions API showed no push run for that commit and
no queued or in-progress jobs at the post-push check. No workflow or build was
started.

### Expo EAS Build provider for RxProbe

The account and GitHub repository connection were confirmed by the user.
This finalization started from the clean `main` checkout at the user-specified
reference revision `5a816c585e04c7ebfeb4cf6016a10c5454516036`.
`app.json` now identifies owner `nw09s-team`, slug `recompilex-rxprobe` and
project ID `9fcba341-31d7-42bb-95c3-72108b47d805`. EAS CLI requires a
project-root `package.json`; a minimal metadata-only manifest was added with no
dependencies or scripts. The native CMake/Xcode project remains authoritative,
with no Expo SDK or React Native packages.

Reviewed current Expo custom-build, workflow syntax, workflow run, iOS
infrastructure, Build-from-GitHub and app configuration documentation from
`expo/expo` commit `a9e2019835b448f60b08cb5486e58d14daac529d`. The EAS CLI
source at `expo/eas-cli` commit `5d630522944bb8b2174b125531f84bac6d3ab05e`
reports version 28.3.1 and provides a hidden `--eas-json-only` flag for local
profile parsing. Expo's current custom build schema accepts `.eas/build/*.yml`,
`eas/checkout`, shell commands, Homebrew installs and `eas/upload_artifact`.
The iOS `type: build` job supports the `macos-medium` worker; Expo lists 5
efficiency cores, 20 GiB unified memory and 125 GiB SSD.

The profile pins `macos-tahoe-26.5-xcode-26.6`, which Expo currently lists as
the SDK 57 iOS image (macOS Tahoe 26.5.2, Xcode 26.6). Expo warns that apps
built on Xcode 27 images only launch on iOS 27 when using UIKit scenes. RxProbe
currently uses `UIApplicationDelegate` without scene lifecycle support, so
pinning Xcode 26.6 avoids that documented compatibility risk. The workflow
worker (`macos-medium`) and Xcode image are separate settings.

The custom build calls the shared `tools/ios/build-rx-probe.sh`, which fixes the
target at iOS ARM64 / iOS 18.0 regardless of host architecture. It disables
Xcode signing, checks the app bundle and ARM64 executable, checks that no code
signature or provisioning profile exists, and creates
`RxProbe-unsigned.ipa` at the repository root. The custom config uploads that
file once as `build-artifact` named `RxProbe-unsigned`. Expo schema allows one
upload for that artifact type per build job; there is no competing
`buildArtifactPaths` profile entry. This produces an unsigned IPA without
Apple Developer credentials; separate signing is still required for device
installation.

The checked-in Expo workflow has only `workflow_dispatch`; no push, pull
request or schedule triggers are present. The existing GitHub Actions
workflows and shared build script were preserved. Expo's workflow docs say
manual starts use `eas workflow:run` or its REST API; dashboard docs describe
monitoring and rerunning runs, not an initial dispatch button. Expo's separate
Build-from-GitHub dashboard flow does support selecting the Git ref, platform
and profile, but its docs require at least one successful CLI-initiated EAS
build for each platform first. The project has no successful EAS build yet.
That dashboard UI starts a direct EAS Build rather than dispatching this
Expo Workflow. The manual workflow CLI uploads local project files by default;
branch/commit flags label the run but do not substitute remote GitHub files.
Detailed launch steps and this distinction are recorded in [IOS.md](IOS.md).

Expo's Free plan offers a limited monthly quantity of low-priority builds
without overage charges. The static docs do not give a stable numeric quota,
maximum build time, artifact storage quota or retention period. The worker's
125 GiB SSD is temporary, not artifact storage. CMake/Ninja installation adds
time to a fresh VM. Expo supports custom build caches; this probe does not add
one because it has no large dependency build. Future C++ library builds should
key caches by image, SDK, compiler, CMake/Ninja versions, configuration and
recursive submodule revisions.

EAS CLI 28.3.1 was installed into a temporary `/tmp` npm cache. The local
command
`eas config --platform ios --profile rxprobe-unsigned --json --eas-json-only`
passed without authentication and returned `withoutCredentials: true`, the
custom config path and pinned image. Before adding `package.json`, EAS CLI
rejected the checkout as not being a project directory; adding the minimal
manifest resolved that root-discovery requirement. Full app/project config
resolution and `eas workflow:validate` were attempted without credentials and
each returned that an Expo user account is required. JSON/YAML syntax and
local workflow assertions are validated; the
remote custom config, macOS build, artifact download and physical-device
install remain unverified. No EAS or GitHub build was started.

The validated integration changes are published on `main` in
`304f954063c1f902e51fd14233a27483d77ed5ad`. The status and task documentation
were published by fast-forward in `c3503d222e6508cd8090bcacb845c7622e003530`;
both commits include `[skip ci]`. The Actions API reported no run for the push
and no queued or in-progress jobs. No provider build or workflow was dispatched.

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
job logs or cancellation reason, so this run does not establish whether Expo
would reduce the queue delay. No run was started by this investigation.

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

Use Expo's EAS Build custom configuration for the RxProbe provider experiment.
Keep the CMake/Xcode project and GitHub repository authoritative, and call the
same packaging script from both manual providers. Use the Expo `withoutCredentials`
profile and explicit Xcode signing-off flags so building an unsigned IPA does
not depend on Apple credentials. Keep the first provider path manual-only.
Defer persistent C++ cache configuration until the larger Ninja-based library
build is integrated, where a cache can be keyed by pinned SDK/compiler/tool and
dependency revisions.

The EAS project has a minimal `package.json` because EAS CLI uses that file to
locate the project root. It contains no dependencies or scripts, preserving the
native CMake/Xcode build without introducing React Native. Pin Expo's documented
macOS Tahoe 26.5 / Xcode 26.6 image: RxProbe currently uses the UIApplication
delegate lifecycle and Expo warns of an iOS 27 launch requirement for Xcode 27
images when apps do not use UIKit scenes.

## Local validation and test results

### Expo EAS configuration

- `python3 -m json.tool app.json`, `eas.json` and `package.json` parsed
  successfully. Static assertions checked owner, slug, project ID and the
  absence of package dependencies.
- EAS CLI 28.3.1's offline command
  `eas config --platform ios --profile rxprobe-unsigned --json --eas-json-only`
  passed without credentials. It resolved `config: rxprobe-unsigned.yml`,
  `withoutCredentials: true` and image
  `macos-tahoe-26.5-xcode-26.6`.
- The full `eas config` app/project resolution was attempted without an Expo
  login; it returned “An Expo user account is required to proceed.” Expo's
  official `eas workflow:validate` command returned the same authentication
  requirement. YAML syntax and workflow structure were therefore also checked
  locally with PyYAML and static assertions. No workflow or provider build was
  started.
- Expo's official current docs confirm the Xcode image, `macos-medium` worker,
  custom build steps, manual dispatch, artifact type and Build-from-GitHub
  prerequisite. Local Linux cannot validate a macOS/Xcode execution or the
  actual unsigned IPA artifact.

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
   `guest arena:` startup lines, `map direct:` first success or failure and
   any `guest arena exhausted:` line from `player.log` or the device console.
   Compare the largest host mapping with the reported guard size. Check
   the host limit, reserved and returned bytes, retained bounds,
   effective alignment, hint, total free bytes and largest aligned gap.
   Check how far guest execution proceeds. A first success alone cannot rule
   out a later failed allocation.
2. The RxProbe IPA workflow has no artifact from the cancelled run. A user
   must initiate the manual workflow; then verify generation, signing, loading
   and execution on an iPhone independently of RxPlayer.
3. The three earlier tooling failures and ten convention errors remain
   separate. No unrelated cleanup or GPU changes were made.
4. The Release bridge test crashes were investigated independently. All ten
   Release recompiler tests now pass; the two bridge tests passed three
   consecutive reruns. They are not implicated by this player crash.
5. The hosted macOS runner choices have not been exercised by actual Xcode
   builds. User initiation of each desired manual workflow is needed to verify
   its hosted image and end-to-end iOS build. The runner dropdown defaults to
   `macos-15`; other choices can be tested individually.
6. Expo configuration and EAS profile validation are complete, but the custom
   workflow schema validator requires an Expo login. No provider build has
   run, so the macOS worker, Xcode execution, unsigned IPA, artifact download
   and physical-device install remain unverified. Expo's static docs do not
   state stable free quota, build timeout, artifact storage quota or retention.
   Its Build-from-GitHub dashboard requires a prior successful CLI-initiated
   iOS build; the user must initiate that bootstrap build to use the dashboard
   GitHub route.
7. The Linux EAS submission workflow and `.easignore` are locally validated,
   but have not run. The user must save `EXPO_TOKEN` as a repository secret and
   manually dispatch **Submit RxProbe to Expo EAS**. Expo's generic CI guide
   recommends a prior successful local CLI build; the first dispatch may
   reveal that Expo requires this bootstrap despite the already-linked project
   and configured unsigned profile.

## Pending user decisions and authorizations

- The next iPhone test needs the rebuilt libc and libkernel from the published
  revision. Provide sanitized diagnostics and progress, plus a redacted crash
  stack if termination recurs. Keep game data local. For the separate probe,
  initiate the manual workflow and report the OS version and last recorded
  stage or matching result.
- Routine validated fast-forward pushes to `icbto09/RecompileX` main are
  authorized. Include `[skip ci]` and review triggers before each push.
  Preserve published history. CI builds require separate explicit authorization.
- To validate an actual hosted build, initiate the requested **iOS libraries**
  or **RxProbe unsigned IPA** workflow from Actions and select a runner. No
  workflow was started for this implementation. MacinCloud remains unconfigured
  until the selected plan and runner details are confirmed.
- Expo account, project, owner, project ID and GitHub repository connection
  are confirmed by the user and recorded in `app.json`. No Expo credentials are
  available in this environment. To use the Build-from-GitHub dashboard, the
  user must first run a successful iOS EAS build from a clean checkout of
  published `main`, then choose **Builds → Build from GitHub → main → iOS →
  rxprobe-unsigned** and start it. To dispatch the checked-in manual workflow,
  run `eas workflow:run .eas/workflows/rxprobe-unsigned.yml` from a clean
  published checkout, or use Expo's workflow REST API. No workflow or provider
  build was started; CI and manual provider verification remain user-initiated.
- To submit through the new GitHub workflow, create a least-privilege Expo
  access token limited to `nw09s-team`, save it as repository secret
  `EXPO_TOKEN`, then manually run **Actions → Submit RxProbe to Expo EAS → Run
  workflow** for a published revision. The run summary will show the Expo build
  URL when the CLI output contains one. No workflow or Expo build was started
  here; the URL is therefore not yet available.
- Keep game files, credentials, secrets and private transcripts out of GitHub.
