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

The workflows do not configure concurrency groups, so starting another manual run will not supersede a pending run or cancel an active run through a same-ref concurrency policy. Multiple runs may consume separate hosted runners at the same time. A MacinCloud self-hosted option will only be considered after the selected plan and runner registration are confirmed; no unconfigured runner is exposed in these dropdowns.

The workflow definitions and runner labels can be checked locally, but this Linux development environment cannot verify an actual macOS/Xcode build. Select each requested runner in a user-initiated `workflow_dispatch` run to establish its end-to-end build support.

FFmpeg comes from the same vcpkg recipe as the desktop packages (`3rdparty/ffmpeg-core/ffmpeg.patch`), at the vcpkg commit that patch was made for, built with the `arm64-ios-release` triplet in `tools/ios/triplets`. The first run builds it (about half an hour); later runs take it from the cache.

### Expo EAS Build alternative

RxProbe is the initial Expo proof of concept. GitHub remains the source of
truth. The Expo project is linked to the user's account and repository. Its
configuration identifies owner `nw09s-team`, slug `recompilex-rxprobe` and EAS
project ID `9fcba341-31d7-42bb-95c3-72108b47d805` in `app.json`. EAS CLI also
requires a project-root `package.json`; the checked-in manifest contains only
the package name, version and `private` flag, with no dependencies or scripts.
No Expo SDK or React Native package is used by the native CMake/Xcode app.

The `rxprobe-unsigned` iOS profile in `eas.json` selects the custom config
`.eas/build/rxprobe-unsigned.yml`, sets `withoutCredentials: true` and pins
Expo's documented `macos-tahoe-26.5-xcode-26.6` iOS image. Expo currently
labels this image `sdk-57`; it runs macOS Tahoe 26.5.2 and Xcode 26.6. The
image is pinned explicitly because Expo warns that apps built on Xcode 27
images launch on iOS 27 only when they use the UIKit scene lifecycle. RxProbe's
`ProbeDelegate` uses the application-delegate lifecycle, so the Xcode 26.6
image avoids that compatibility risk. The separate Expo Workflow worker is
`macos-medium` (5 efficiency cores, 20 GiB unified memory, 125 GiB SSD); the
worker selection does not determine the Xcode image.

The custom config uses documented YAML under `.eas/build`, performs checkout
and shell steps, installs CMake and Ninja with Homebrew, and calls the same
[RxProbe build script](../../tools/ios/build-rx-probe.sh) as GitHub Actions.
The script logs the host architecture and Xcode SDK, but always configures
CMake for iOS ARM64 at deployment target 18.0. The native project uses CMake's
Xcode generator. CMake, Ninja and Xcode are native tools on the macOS worker;
the target remains iOS ARM64. No game data or other app payload is included.

The profile and script disable Xcode signing. No Apple Developer signing
credentials are required to generate the unsigned `RxProbe-unsigned.ipa`.
The build script verifies the ARM64 executable and absence of a code signature
or provisioning profile, then writes the IPA at the repository root. The custom
config uploads that exact path once as artifact type `build-artifact`, named
`RxProbe-unsigned`. Expo's current schema allows this upload and limits each
artifact type to one upload per build job; the profile has no
`buildArtifactPaths` entry that would cause a duplicate upload. The IPA still
needs a separate user-controlled signing method before iPhone installation.

The Expo workflow at `.eas/workflows/rxprobe-unsigned.yml` has only
`workflow_dispatch`; do not add push, pull request or schedule triggers. The
existing GitHub Actions RxProbe workflow and its runner choices, artifact name,
ZIP layout and retention remain unchanged. Publishing this configuration
starts no workflow or build.

The repository also has a GitHub Actions route for submitting an EAS build:

### GitHub Actions EAS submission

The repository also provides a manual Linux submission workflow at
`.github/workflows/eas-submit-rxprobe.yml`. It checks out the exact published
revision selected in the Actions dispatch form, installs Node.js 22 and the
pinned EAS CLI 28.3.1, then runs
`eas build --platform ios --profile rxprobe-unsigned --non-interactive
--no-wait`. Expo documents that `--no-wait` exits when the build is submitted
and prints a link to the build in the Expo dashboard, so the Ubuntu runner does
not remain active during the macOS build. The workflow places that link in the
GitHub Actions run summary when it can parse it from the CLI output. It does
not upload an IPA to GitHub; Expo hosts the build and its unsigned IPA.

Before the first run:

1. Sign in to the Expo account that can access `nw09s-team`. Open [Expo Access
   tokens](https://expo.dev/settings/access-tokens), create a personal access
   token and enable **Limit access** if offered. Select only the
   `nw09s-team` account and the least-privilege role that can start builds
   (Developer is the documented default for build integrations). Copy the
   token securely into the next step.
2. In the GitHub repository, open **Settings → Secrets and variables →
   Actions → New repository secret**. Name it exactly `EXPO_TOKEN`, paste the
   token into the secret value and save. Do not put the token in chat, a file,
   a commit or a command line. Revoke it from Expo Access tokens if it is
   exposed.
3. Open **Actions → Submit RxProbe to Expo EAS → Run workflow**, choose the
   published branch or revision, then select **Run workflow**. The workflow
   summary shows the Expo build link when EAS prints one. Follow that link to
   inspect the build and download the unsigned IPA from Expo.

The workflow uses `workflow_dispatch` only. `actions/checkout` checks out
`github.sha` from the selected dispatch ref and does not persist its GitHub
credentials. `EXPO_TOKEN` is supplied only to the submission step. The root
`.easignore` retains the existing `.gitignore` rules and additionally excludes
game payloads, crash reports, private logs, conversation transcripts, signing
credentials, Git metadata and generated IPA/Xcode build outputs. The workflow
packages no game data and does not send the GitHub token to Expo. The selected
GitHub revision is the source archive submitted by EAS.

The `rxprobe-unsigned` profile sets `withoutCredentials: true`, and the shared
build script disables and verifies Xcode signing. Apple Developer signing
credentials are not needed to build the unsigned IPA. The IPA still needs a
separate user-controlled signing method before installation on an iPhone.

Expo's [CI build guide](https://docs.expo.dev/build/building-on-ci/) recommends
one successful CLI-initiated build from a local terminal per platform before
using non-interactive CI, because the first run can create configuration that
would otherwise require prompts. This project already has the EAS project ID,
iOS bundle identifier, build profile and unsigned credential setting, but has
no completed EAS build. The new workflow is configured for the first CI
submission; if Expo still blocks that first submission, a user will need to
run the documented one-time iOS CLI bootstrap build from a clean published
checkout. This implementation did not start that build.

The other two manual Expo paths remain separate:

1. **GitHub-backed Build page:** Expo requires one successful CLI-initiated
   EAS build for each platform before enabling Build from GitHub. This project
   has no successful EAS build yet. From a clean checkout of published `main`,
   a user can first run `eas build --platform ios --profile rxprobe-unsigned`.
   This is a provider build and must be manually started by the user; it uses
   the local checkout snapshot. After it succeeds, open the project's [Builds
   page](https://expo.dev/accounts/nw09s-team/projects/recompilex-rxprobe/builds),
   click **Build from GitHub**, choose Git ref `main`, platform **iOS**, and
   profile `rxprobe-unsigned`, then click **Build**. That dashboard action
   uses the connected GitHub repository and starts a direct EAS Build. It does
   not dispatch the checked-in Expo Workflow. Download the IPA from that
   build's details page.
2. **Checked-in Expo Workflow:** Expo's documented start command is
   `eas workflow:run .eas/workflows/rxprobe-unsigned.yml`. The dashboard then
   shows the run and its uploaded `RxProbe-unsigned` artifact. By default the
   CLI uploads the local project snapshot; `--git-branch main` and
   `--git-commit-hash <sha>` add branch/commit labels but do not replace that
   uploaded source with a GitHub checkout. Run it from a clean checkout of the
   published revision if this route is selected. Expo's workflow REST API can
   also dispatch a workflow manually. The dashboard documentation describes
   viewing and rerunning runs, not a separate first-run dispatch button. Open
   the project's [Workflows page](https://expo.dev/accounts/nw09s-team/projects/recompilex-rxprobe/workflows)
   to monitor the run and download the named artifact.

Expo Git checkout is shallow. The RxProbe build has no submodule dependency,
so it skips recursive submodule initialization; future iOS libraries or
RxPlayer builds can add `git submodule update --init --recursive`. Private
submodules need separately managed repository access. Expo's free plan has a
limited monthly quantity of low-priority builds without overage charges, but
the published static pricing documentation does not give a stable numeric
quota or build timeout. Artifact storage quota and retention are also not
specified there. The `macos-medium` SSD is temporary worker disk, not
persistent artifact storage. CMake/Ninja install time adds to each fresh VM.

Expo supports custom build caches. This probe does not enable a dependency
cache because it has no large C++ dependency build and does not use the iOS
libraries' Ninja/ccache path. When those builds are integrated, key caches by
the worker image, SDK, compiler, CMake/Ninja versions, configuration and
recursive submodule revisions. Expo's standard npm and CocoaPods caches do not
accelerate the C++ build.

The account/project and GitHub repository connection are confirmed by the
user. No Apple credentials are needed for the unsigned IPA. A user must
initiate the first EAS build to verify the Expo worker, custom build execution,
artifact download and iPhone installation after signing.

Official references:

- [Trigger EAS builds from CI](https://docs.expo.dev/build/building-on-ci/),
  [ignore files via `.easignore`](https://docs.expo.dev/build-reference/easignore/),
  [Expo access tokens](https://docs.expo.dev/accounts/programmatic-access/)
- [Custom builds](https://docs.expo.dev/custom-builds/get-started/), [schema](https://docs.expo.dev/custom-builds/schema/)
- [EAS configuration](https://docs.expo.dev/eas/json/), [project setup and `extra.eas.projectId`](https://docs.expo.dev/tutorial/eas/configure-development-build/)
- [iOS build infrastructure](https://docs.expo.dev/build-reference/infrastructure/), [Expo Workflows syntax](https://docs.expo.dev/eas/workflows/syntax/)
- [Workflow run management](https://docs.expo.dev/eas/workflows/manage-workflow-runs/), [first workflow](https://docs.expo.dev/tutorial/cicd/first-workflow/)
- [Expo Build from GitHub](https://docs.expo.dev/build/building-from-github/), [billing plans](https://docs.expo.dev/billing/plans/), [build limitations](https://docs.expo.dev/build-reference/limitations/)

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
