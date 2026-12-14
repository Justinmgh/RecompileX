# iOS port (RecompileX)

RecompileX is a fork of AnyPS5 that aims to run PS5 games natively on an iPhone. AnyPS5 already turns a PS5 executable into a native program that links against reimplemented system libraries. On a PC or an Intel Mac the game's code stays x86-64 and runs directly on the CPU. An iPhone has an ARM64 CPU and allows no just-in-time translation without a debugger attached, so the port needs three things:

1. **The system libraries built for iOS ARM64.** This is the first stage and needs no game files.
2. **A static recompiler** that turns the game's x86-64 code into ARM64 when it is converted, and small bridges where recompiled code calls a library, since the two follow different calling conventions (System V x86-64 and AAPCS64). How it works and where it stands: [RECOMPILER](RECOMPILER.md).
3. **An iOS app** that holds the recompiled game and the libraries, with the game's data imported on the device.

## Stage 1: the libraries

### Building

The iOS build is a cross build: it runs on a Mac and makes code for the iPhone. Some steps of the build run small programs that generate code (the NID patcher, the glslang shader compiler, the SQLite parser generators). A program built for the iPhone cannot run on the Mac, so those are built for the Mac first:

```
tools/ios/build-host-tools.sh ../host-tools
tools/ios/build-ffmpeg.sh ../ffmpeg-ios
cmake -S . -B build-ios -G Ninja \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=18.0 \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
  -DANYPS5_HOST_TOOLS_DIR=../host-tools -DFFMPEG_PREBUILT_DIR=../ffmpeg-ios
cmake --build build-ios --target libs -- -k 0
```

The **iOS libraries** workflow (`.github/workflows/ios-libs.yml`) does the same on GitHub. It only runs when started from the Actions tab. With *keep going* on, it builds everything it can and the run summary lists every library that failed and why, grouped by kind.

### Selecting a macOS runner

Both the **iOS libraries** and **RxProbe unsigned IPA** manual workflows offer these standard GitHub-hosted runners:

| Workflow option | Host architecture and profile | iOS target |
| --- | --- | --- |
| `macos-15` (default) | Apple Silicon ARM64 (M1), 3 vCPU, 7 GB RAM | ARM64 |
| `macos-26` | Apple Silicon ARM64 (M1), 3 vCPU, 7 GB RAM | ARM64 |
| `macos-15-intel` | Intel x86-64, 4 vCPU, 14 GB RAM | ARM64 |
| `macos-26-intel` | Intel x86-64, 4 vCPU, 14 GB RAM | ARM64 |

GitHub's current [hosted runner documentation](https://github.com/github/docs/blob/main/data/reusables/actions/supported-github-runners.md) lists all four labels for public and private repositories with these profiles. The [macOS runner images](https://github.com/actions/runner-images/tree/main/images/macos) provide the corresponding Xcode and iOS SDK toolchains. Image contents change over time; each run prints and keys its selected macOS version, Xcode build, iPhoneOS SDK, Clang, CMake and Homebrew build-tool versions.

The workflow dropdown chooses the **build host** only. The host tools and generators are built for the selected runner's native architecture. CMake and Xcode continue to cross-compile the libraries, FFmpeg and RxProbe for iOS ARM64 with an iOS 18.0 deployment target on both Intel and Apple Silicon hosts. The setup step verifies that the selected label agrees with `uname -m`, records the active Xcode in `DEVELOPER_DIR`, and exports the fixed iOS target settings.

To select a runner, open **Actions**, choose either manual workflow, select the branch, and use **Run workflow**. Choose an option in **GitHub-hosted macOS runner**; `macos-15` remains selected by default and preserves the existing runner choice. All existing iOS library inputs, artifact names and packaging steps remain available. The unsigned RxProbe artifact keeps its existing name and retention period.

The caches are separated by runner label and host architecture. Their toolchain fingerprint includes the macOS image build, Xcode and iOS SDK, Clang, CMake and installed Homebrew build-tool versions; dependency fingerprints include recursive submodule revisions and the FFmpeg patch, build recipe, triplet and packaging script. A cache created with a different SDK, compiler, runner architecture or dependency revision will not be reused.

The workflows do not configure concurrency groups, so starting another manual run will not supersede a pending run or cancel an active run through a same-ref concurrency policy. Multiple runs may consume separate hosted runners at the same time. Bitrise remains absent from these dropdowns until its personal-account runner security prerequisites and pool configuration are verified.

The workflow definitions and runner labels can be checked locally, but this Linux development environment cannot verify an actual macOS/Xcode build. Select each requested runner in a user-initiated `workflow_dispatch` run to establish its end-to-end build support.

FFmpeg comes from the same vcpkg recipe as the desktop packages (`3rdparty/ffmpeg-core/ffmpeg.patch`), at the vcpkg commit that patch was made for, built with the `arm64-ios-release` triplet in `tools/ios/triplets`. The first run builds it (about half an hour); later runs take it from the cache.

### Alternative macOS runner providers

GitHub remains the source repository and the existing manual GitHub-hosted
workflows remain the supported build path. Their macos-15, macos-26,
macos-15-intel and macos-26-intel choices and macos-15 defaults are unchanged.
They continue to package the unsigned IPA and upload the existing GitHub Actions
artifacts.

#### Bitrise Build Hub: primary third-party runner option

Bitrise Build Hub is the primary alternative. The user reports that its GitHub
App is connected to personal account `icbto09`, the repository is public, the
planned pool is `bitrise-macos-arm64`, and its 14-day trial expires
2026-12-28. Personal GitHub accounts require repository-specific pools and do
not have runner groups. Keep the pool unconfigured/disabled until its security
and machine details are verified; no runner label is exposed in the workflow.

Official [machine-pool documentation](https://docs.bitrise.io/en/bitrise-build-hub/build-hub-for-github-actions/creating-machine-pools-for-github-actions)
shows automatic pool labels in the `bitrise-runner-<pool-name>` form, image
labels such as `image:xcode-26`, machine labels and optional custom labels.
The configured image/machine labels need to be read from the actual pool.
Labels route a job to a runner; they do not authorize a workflow. The personal
account model has no runner-group allowlist to restrict eligible workflows.
GitHub App permissions and repository scope must be reviewed in GitHub's
installation settings even though the user reports the connection succeeded.

Official [workflow configuration](https://docs.bitrise.io/en/bitrise-build-hub/build-hub-for-github-actions/configuring-your-github-actions-workflow)
and [overview](https://docs.bitrise.io/en/bitrise-build-hub/build-hub-for-github-actions/build-hub-for-github-actions-overview)
describe on-demand machine provisioning and shutdown after a job. They do not
provide an explicit guarantee of per-job VM isolation, disk sanitization,
tenant isolation or runner credential destruction. Treat those properties as
unverified and obtain written confirmation from Bitrise before activation.
The docs describe M4 Pro Apple Silicon and a current-Xcode image, but the
actual pool's CPU/memory/storage, Xcode build, SDK, installed tools and custom
labels remain to be checked. The pool must use ARM64 host tooling while the
native build continues to target iOS ARM64 independently.

Because this is a public personal repository, a repository-specific pool is
not an adequate workflow authorization boundary. A workflow in the repository
can request its labels, and the user-selected approval setting only gates
external workflow runs; it does not prove isolation after a run is approved.
Never run public pull-request code on this runner. Any future Bitrise job must
be a separate `workflow_dispatch` job restricted to the trusted `main` ref,
with a provider-specific preflight and verified labels. Add a GitHub Environment
with the repository owner as a required reviewer so a manual dispatch still
waits for explicit approval before the job reaches the self-hosted runner. Keep
public PR checks on GitHub-hosted runners. Require protected review for `main`
and `.github/workflows/**` before considering activation.

The user reports selecting GitHub's **Require approval for all external
contributors**, **Read repository contents and packages permissions** as the
default token permissions, and disabling Actions from creating or approving
pull requests. These values could not be independently inspected through the
available GitHub API. Verify them in repository settings. They are defense in
depth; explicit per-job permissions can still grant writes for maintenance.

#### WarpBuild: investigation discontinued

The user confirmed WarpBuild does not support personal GitHub accounts. Stop
the integration investigation and do not add its labels or workflow support.

#### Codemagic: independent secondary build provider

Codemagic is an independent CI service rather than a GitHub Actions runner. Its
GitHub integration can read a personal repository, and a codemagic.yaml
pipeline can execute shell commands, CMake, Ninja and Xcode without React
Native or other app dependencies. The current documentation lists M2 and M4
Mac mini machines; its macOS versions page lists Xcode 27.2. Documented
M2/M4 configurations include 8-core/12-GB and 10-core/16-GB machines with
294-GB disks. M4 and some newer machine types require billing to be enabled;
review current account pricing and availability before choosing them.

Codemagic remains a secondary independent build-provider candidate. If
evaluated, install its GitHub App on the personal account with access limited
to this repository, connect the project, and omit automatic push/pull-request
triggers. Start builds from Codemagic's UI only after explicit authorization.
No Codemagic configuration or app dependency is added as part of this audit.

#### Toolchain and activation checks

The shared scripts expect a macOS host with Xcode command-line tools, an
iPhoneOS SDK, CMake, Ninja, Homebrew, ccache and pkg-config. The workflows
currently install Homebrew tools on GitHub-hosted images. Third-party images
must be audited for every tool; add explicit installation steps only after
confirming provider support. Never infer target architecture from the host:
host generators are native to the runner, while the iOS cross-build target is
ARM64 with deployment target 18.0. The existing runner preflight checks
architecture, selected Xcode and SDK, Clang, CMake and tool versions.

The preflight script currently accepts only the four GitHub-hosted labels and
maps those labels to expected ARM64 or x86-64 hosts. A future provider path
must add an explicit provider-specific architecture input or verified host
detection; it cannot pass a third-party pool label to the current script. The
provider integration must also verify Homebrew and each required package
instead of assuming the GitHub image setup applies.

GitHub workflow_dispatch choice inputs are static and cannot dynamically hide
an unconfigured provider option. Keep the current dropdowns unchanged until
Bitrise isolation, pool labels, architecture, Xcode/SDK image, installed tools,
repository scope and artifact behavior have been verified. Any future provider
job must require trusted `main` and manual dispatch; never add push,
pull-request, schedule or automatic cancellation triggers. The two existing
iOS build jobs now have a `main` ref condition, so selecting another ref skips
the job. This guard complements GitHub protections and is not a runner
authorization mechanism.

Official references:

- [Bitrise Build Hub machine pools](https://docs.bitrise.io/en/bitrise-build-hub/build-hub-for-github-actions/creating-machine-pools-for-github-actions), [workflow configuration](https://docs.bitrise.io/en/bitrise-build-hub/build-hub-for-github-actions/configuring-your-github-actions-workflow), [Build Hub overview](https://docs.bitrise.io/en/bitrise-build-hub/build-hub-for-github-actions/build-hub-for-github-actions-overview)
- [Codemagic macOS versions](https://docs.codemagic.io/specs/versions-macos/), [YAML workflow](https://docs.codemagic.io/yaml-basic-configuration/yaml-getting-started/), [machine types](https://docs.codemagic.io/knowledge-codemagic/machine-type/)

### What the iOS configuration changes

| Change | Why |
| --- | --- |
| `CMAKE_SYSTEM_NAME=iOS` skips the x86-64 lock on Apple hosts | The desktop Mac build is x86-64 only, because the game code it runs is x86-64 under Rosetta |
| `cmake/HostTools.cmake` imports the generators from `ANYPS5_HOST_TOOLS_DIR` in any cross build | Generators built for the target cannot run on the build machine |
| `nid_patcher`, `glslang` and the SQLite tools come from there | Same reason |
| Mach-O NID patching rounds `__LINKEDIT` to 16 KiB pages for ARM64 images | ARM64 Mach-O segments are 16 KiB aligned; x86-64 ones 4 KiB |
| Libraries are linked with `-no_adhoc_codesign` | The ARM64 linker signs every image, and the NID patcher cannot grow a signed image; the app is signed when it is packaged |
| No mimalloc on iOS | Its macOS mode replaces the system allocator through interposing and a restart with `DYLD_INSERT_LIBRARIES`, neither of which iOS allows |
| No libusb on iOS | It needs IOKit, which iOS apps cannot use; `libSceUsbd` needs another answer |
| The relinker and the library oracle are not built | They are tools that run on the Mac, not on the phone |
| `cmake/IosDarwinHeaders.cmake` copies `mach/mach_vm.h`, `libproc.h`, `sys/proc_info.h`, `net/route.h`, `net/if_media.h`, `netinet/tcp_fsm.h` and `sys/random.h` from the macOS SDK into the build | The iOS SDK leaves these out (or stubs `mach_vm.h` with an error) although the iPhone runs the same XNU kernel and exports what they declare |
| pixman builds its SSE2 and SSSE3 code only on x86-64; libusb builds its null backend on iOS | There is no SSE on ARM64, and no USB access for apps |
| `ANYPS5_RX_BRIDGES` (on by default) generates `rx_bridges/<library>/Bridges.cpp` for every library and links `rx_runtime` as a shared library ([RECOMPILER.md](RECOMPILER.md#bridges-for-anyps5s-libraries)) | Recompiled game code calls the libraries by the x86-64 convention, and each bridge converts one export's arguments and result; the probe that classifies structs compiles the headers for `x86_64-apple-macos`, so the macOS SDK must be installed, as it is with Xcode |

### What to expect from the first build

Most of the code is portable C++ and should build as it is. The failures fall into a few kinds:

- **Host code with x86 instructions or intrinsics** that has a portable or ARM64 equivalent: SIMD string and memory routines (`libc/src/Strings.cpp`, `libSceLibcInternal/VectorAlgorithms.cpp`), time stamps (`rdtsc`), spin-wait hints (`pause`), host CPU queries (`libkernel/System/src/HostCpu.cpp`), the AGC driver's guest memory helpers. These are fixed one by one.
- **Code that works on the guest CPU's state**: x87 and MXCSR control words, guest TLS through `fs`, thread and fiber start trampolines, user contexts, `setjmp`/`longjmp`, exception unwinding through guest frames, and the export forwarders of `libSceLibreSsl3` and `libSceNKWebKit`. Natively the game's code and these libraries share one x86-64 CPU. On the iPhone the game's registers live in the recompiler's context structure, so these places become calls into the recompiler runtime. They are designed together with stage 2.
- **macOS-only APIs** that iOS lacks or restricts: process restart and `execv`, AppKit, parts of the Mach VM interface. Each gets an iOS path.
- **Libraries with no iOS counterpart** (USB): they get a stub that reports the device as absent through `NotImplemented_nid_no_patch`.


### Where the port stands

All 414 libraries build for iOS ARM64 and are NID-patched, with no failed steps, on the `ios-libs` workflow's macOS runner.

libc and libkernel no longer depend on running on an x86-64 CPU, and neither do `libSceLibcInternal`, `libSceFiber`, `libSceAudio3d` and `libSceAudioPropagation`:

- The guest's MXCSR, x87 control word and flags are read and written through `GuestCpu.hpp`, which on ARM64 goes to the calling thread's recompiler context.
- `long double` is the host `double` on Apple ARM64 (`GuestLongDouble.hpp` converts the guest's 80-bit values), as decided for the first games.
- The variadic exports receive the guest's System V `va_list` through the recompiler's bridges; `HostVaList.hpp` keeps native callers on x86-64 working as before.
- `PortableSse.hpp` gives `VectorAlgorithms.cpp` the 38 SSE intrinsics it uses with x86 results, checked against the real instructions.
- Guest threads start through `rx::CallGuest` on ARM64.
- `setjmp`/`longjmp`, `sigsetjmp`, user contexts and fiber switching stop with `NotImplemented` on ARM64 until the recompiler handles non-local control flow. Their exact limits are in the debt files of each library.

These were checked by compiling every source file of these libraries for ARM64 on Linux and by comparing each replacement with the x86 instruction it stands for. The Apple-specific paths are checked by the iOS build.

## Stage 3: the player app

The player is one iOS app, `RxPlayer`, that runs a recompiled game. It holds no game content. The **iOS libraries** workflow builds it when its *player* input is on, and uploads `RxPlayer-unsigned.ipa` with the libraries:

- `Payload/RxPlayer.app/RxPlayer`, built from `core/recompiler/player/Player.mm`.
- `Frameworks/`: the 414 libraries, `librx_runtime.dylib` and MoltenVK (`libMoltenVK.dylib`, from the MoltenVK release named in the workflow) as the Vulkan driver.

A game is added outside GitHub: its recompiled library goes into the app as `Frameworks/Game.dylib`, and its data folder goes into the app's Documents folder as `app0`. LiveContainer (or another signer) signs the app when it is installed.

When the app opens it:

1. writes everything the game and the libraries print to `Documents/player.log`;
2. stops with a message on screen if `Documents/app0` or `Game.dylib` is missing;
3. points `ANYPS5_VULKAN_LIBRARY` and `SDL_VULKAN_LIBRARY` at the bundled MoltenVK, and makes Documents the working folder, so `/app0` is `Documents/app0`;
4. loads `Game.dylib` and starts the guest with `Aps5StartGuest_nid_no_patch`, which runs the game on its own thread while the main thread serves the run loop that UIKit and SDL need. The game thread enters the guest's entry point through `EnterGuestMainStack_nid_no_patch`, which on Apple with `APS5_RX_GUEST` gives the guest an 8 MiB stack.

SDL is built with `SDL_MAIN_HANDLED` on iOS, because the player and not SDL owns `main` and the app delegate.

### Converting a game on a PC

Until the player can convert games itself, `tools/ios/convert_game.py` makes a game's library on a Linux PC (or Windows with WSL). It never uses GitHub, so the game stays on the PC. It needs `clang-18`, `lld-18`, `llvm-18`, `g++`, `cmake`, `ninja-build`, `python3` and `zip`, a clone of this repository with the `3rdparty/zydis` submodule, and the unzipped `ios-libs` artifact:

```
python3 tools/ios/convert_game.py --game <folder with eboot.bin> --libs <unzipped artifact> --out <output folder>
```

It unwraps `eboot.bin` (an already decrypted container), relinks it, recompiles it to C++, compiles that for iOS ARM64 and links `<title ID>.dylib` against the artifact's libraries. If the artifact has `RxPlayer-unsigned.ipa`, it also writes `<title ID>.ipa` with the library added as `Frameworks/Game.dylib`. A second run with the same recompiler skips the files that did not change. The compile uses the PC's own C++ headers with Apple's integer types (`tools/ios/host-headers`), because no iOS SDK is available off a Mac.

## Decisions

- **`long double`.** The guest's `long double` is the x87 80-bit format; on Apple ARM64 `long double` is the 64-bit `double`. For now the iOS build converts guest 80-bit values to and from `double`, so `long double` arithmetic and conversions lose precision beyond 53 bits. Exact 80-bit arithmetic in software (for example Berkeley SoftFloat's `extF80`) replaces it if a game needs it.

## Game files

Game files never go into the repository, a workflow or an artifact. They stay on the device or the Mac that converts them.
