# Development tasks

The Game Troubleshooting and Development ChatGPT project maintains the routine
development instructions in this file on `icbto09/RecompileX` main. Before
starting work, Codex reads the latest published version and this file.

Published tasks carry the user's standing authorization for routine development
within repository rules and the user's restrictions. Validate locally, check
workflow triggers and include `[skip ci]` in commits. Push only by fast-forward.
CI builds require separate explicit user authorization. Keep game files,
credentials, secrets and private transcripts out of uploads.

Codex records progress by task title at each meaningful milestone and before
pausing for user input. Include validation results, relevant commits and any
evidence or decision needed to continue in [Development status](DEVELOPMENT_STATUS.md).

## Persistent autonomous execution policy

- A blocker affecting one task does not block the development session. Continue
  independent, authorized and technically feasible implementation work.
- Do not end a session after only diagnosing a problem, recovering repository
  access, completing an investigation or preparing a plan.
- Do not request repeated authorization for previously authorized
  implementation, local testing, documentation or validated publication.
- When one path is blocked, proceed with applicable work and return to it when
  possible. Before ending, review outstanding tasks for additional authorized
  work.
- Pause only when remaining work genuinely requires user input, explicit tool
  approval, physical-device testing, unavailable external resources or a
  consequential architectural decision. Follow sandbox approvals and repository
  security controls at all times.

## Mandatory remote-build preflight and minute conservation

Codemagic has reduced the user's reported free monthly macOS allowance from
500 to 250 minutes. Treat provider minutes as scarce. Before recommending any
provider build:

- Complete every locally feasible compile, regression test and strict warning
  check; validate shell and Python scripts.
- Audit platform-specific APIs, framework imports, direct and transitive linker
  dependencies, generated build configuration and the complete downstream
  packaging, integrity, provenance and artifact-delivery path.
- Record platform-only checks that cannot run locally and the risks they leave
  open. A Linux result does not establish an Apple SDK compile or link.
- Name the smallest sufficient manual target and justify its expected time.
- Obtain independent review and explicit user authorization before any
  provider execution. Do not dispatch or retry builds automatically.

This is a permanent gate for Codemagic, Bitrise, GitHub Actions and any other
provider. Do not upload game files, device logs, SDK resources or credentials.

## Authorized Git recovery

If standard Git transport fails at the managed proxy, use the sandbox's
authorized elevated read-only fetch, requesting tool approval when prompted:
`git fetch origin main`. Inspect HEAD, remotes, status and ancestry first; then
fast-forward only if local work is an ancestor of fetched `origin/main`. Never
reset or discard unique commits or edits to recover repository access.

## Current tasks

- **P0 native Dreaming Sarah gameplay (first gameplay milestone achieved).**
  The user reports that physical iPhone Duo testing on December 15, 2026,
  demonstrated interactive Dreaming Sarah gameplay through LiveContainer with
  graphics, music, sound effects and GameSir G8+ controller input. Treat the
  first interactive scenes as physically validated; full playthrough,
  save/load persistence, repeated-launch stability and broader compatibility
  remain open. The supplied screenshots show gameplay and the main menu.
  The fifth targeted AGC artifact's first rendered frame, Vulkan
  instance/device/surface/swapchain initialization and functional presentation
  remain validated. Earlier guest-memory, formatting, save-data and AGC
  relocation corrections remain validated.

  **Display issue resolved:** the unfolded-launch black screen with audio is
  fixed in the December 18 preview (user-confirmed after **8. Update
  RecompileX**); the PC route's player base still predates the fix. An earlier portrait launch rendered in the upper
  left; landscape-before-launch restored centered fullscreen. Preserve both
  reports and investigate the lifecycle root cause without hardcoded device
  dimensions. Earlier crash logs record an unbridged libc
  `(anonymous namespace)::RetainLocale(GuestLocale::Facet*)` callback at offset
  `0x118b1c` and a separate `/savedata0/-saveindex` miss. Those are prior
  diagnostics, not the status of the newly reported gameplay session. Keep the
  exact typed guest bridge validation and resume that trace if the abort
  reappears. Do not modify gameplay logic for the branding task.

  The first gameplay milestone advances the next P0 to fully offline
  on-device native recompilation. Preserve native ARM64 recompilation,
  LiveContainer compatibility, C++ as the reference backend and the Linux
  conversion pipeline. Do not add JIT, an interpreter backend or conventional
  emulation. Do not initiate a remote build.

- **Official RecompileX branding.** The user-provided branding archive is
  authoritative. The supplied README, logo, AppIcon master and genuine
  Dreaming Sarah screenshots are integrated; the original AnyPS5 README and
  its 17 translations are archived under `docs/upstream`. The native RxPlayer
  build retains the `RxPlayer` executable and bundle ID while adding the
  RecompileX display name and iPhone/iPad icon metadata. The local unsigned-IPA
  branding tool produces a separate IPA and LiveContainer ZIP, rejects signed
  input and verifies existing member hashes. Tests cover 414 PRXs and preserve
  `Game.dylib`, runtime, resources, manifest, entitlements and branding through
  conversion and targeted PRX replacement. The 1280x640 social preview is
  prepared. GitHub repository settings could not be changed: the connector
  reports admin permission but has no About/topics/social-preview update tool,
  and `gh repo edit` returned HTTP 403. The copy-ready description is in the
  README. See the exact WSL command in `docs/dev/IOS.md`; neither the original
  IPA nor its game binaries are changed by the tool. The user has physically
  confirmed the official icon and RecompileX display name inside LiveContainer.
- **Official RecompileX website milestone complete.** The user confirms the live homepage renders official branding and the first gameplay milestone. Keep the existing converter, release assets, progress/history and input-mapper routes. Do not redeploy or pursue history caching/progress optimization absent a correctness issue. Cloud read-only checks of the five public routes were denied by outbound network policy; they are not independently confirmed in this session. See `docs/dev/WEBSITE.md`.
- **P0 fully offline on-device Dreaming Sarah recompilation (physically accepted December 17, 2026).** Phases A–D are complete; P1 RxPlayer enhancements come next. Phase B's streaming game IPA packager (`tools/ios/probe/GamePackage.*`, RxProbe **4. Package Game**) was built (Codemagic run 11, `fca60ee7`) and on December 16, 2026 packaged Dreaming Sarah on the iPhone in 1.8 s; the user reports the installed result works (see Development status). Phase C (on-device compilation and linking) is in progress: steps 1 (generated code that compiles without system headers), 2 (stub link inputs generated from the base IPA, `tools/ios/probe/LinkInputs.*`) and 3 (in-process compile, assemble and link, `tools/ios/toolchain/Toolchain.*`) are implemented and host-tested; step 4, one LLVM, clang and lld build for iOS with RxProbe **5. Compile Challenge** and **6. Compile Part**, was built on Codemagic at `5a16ed4a`; on the iPhone, the compiled challenge and `Part0013.o` are byte-identical to Linux (Part0013 in 4.83 s), so Phase C is accepted. Phase D is implemented (`tools/ios/convert/Convert.*`, RxProbe **7. Convert Game**); the full Linux run matched the PC converter byte for byte, and the Codemagic build at `062cb878` passed. On December 17, 2026 the iPhone compiled all 35 files of Dreaming Sarah, then failed at the link inputs because iOS had removed the document picker's temporary copy of the base IPA; the converter now copies and checks the base first and logs each stage's time. Codemagic run 6 built that fix (`80f7be6a`), and with it the iPhone converted Dreaming Sarah offline in 27 minutes (1,625.9 s) and the converted game was played on December 17, 2026, so P0 is accepted (see Development status). Codemagic's personal minutes are exhausted, so later builds use the free GitHub-hosted workflow or the user's Mac mini, each only with the user's authorization. A later RxProbe build with `b544583d` can also run a packaged compiled challenge. Phase A was physically accepted on December 16, 2026: fresh on-device challenges 1239, 13777 and 33277 were packaged, signed through LiveContainer and returned natively, with 13777 and 33277 entirely in Airplane Mode (see Development status). Phase A's native challenge IPA packaging is implemented. The CoreGraphics link correction is retained, and Xcode's prior working Objective-C runtime linkage remains at its default; duplicate `-lobjc` is advisory unless the linker fails. macOS preflight explicitly selects Xcode `clang++`, checks each shell script separately, runs portable strict-warning tests, and validates target-scoped Release settings for RxProbe and RxReference with `xcodebuild -showBuildSettings`. A hash-, mode- and directory-bound compiled-app provenance record supports revalidating/repackaging a retained `.app` without compiling again. Failed candidates and logs are separate from verified IPA/ZIP/manifest outputs. Run `bash tools/ios/probe/test-host.sh` and repository conventions before review. Linux cannot validate Apple compilation, Xcode settings or physical execution. One manual RxProbe run is the smallest remaining platform check; it requires independent review and explicit authorization. Preserve native ARM64 ahead-of-time code, C++ translation and the desktop pipeline. Never add JIT/interpreter/emulation or use precompiled Dreaming Sarah code for final acceptance. Record device measurements and retain gameplay/presentation issues only where they block acceptance.
- **P1 RxPlayer enhancements (library, quit and diagnostics host-tested; on-screen controls deferred).** Requested by the user on December 17, 2026: (1) a library of several converted games in one player, with main menus in the RecompileX branding; (2) an in-game option to exit the game; (3) on-screen touch controls; (4) a diagnostics overlay with FPS, temperature and memory. Items 1, 2 and 4 are implemented and host-tested (see Development status and [iOS](IOS.md#game-library)): the player opens on a branded library, games live in `Frameworks/Game-<title ID>.dylib` with `RxGame-<title ID>.json`, a three-finger tap opens the in-game menu, *Quit to library* ends the process because a running guest cannot be unloaded, and the overlay shows thermal state because iOS has no battery-temperature API. RxProbe carries the new player as `PlayerUpdate.zip` and swaps it into the chosen base, so the next step is one RxProbe toolchain build (free GitHub-hosted workflow or the Mac mini, only with the user's explicit authorization), then a phone test: convert a second title onto the P0 game IPA, check both games, per-game saves, quit and reopen, and the overlay. Added December 19, 2026 at the user's request, before on-screen controls: display options. The in-game menu's *Display* offers Fit, Fill, Stretch and Zoom (100–300%), saved per title; confirmed on the iPhone with build 15 of `908b8e82`. Item 3 is deferred at the user's request: on-screen controls feed the pad library's state, hide while a controller is connected, and should add a menu button so the menu no longer needs the three-finger tap. The user chose one player holding all converted games over one app per game. Added December 18, 2026 at the user's request: games added and removed as files without reimporting. Inside LiveContainer, RxProbe also writes each converted game to LiveContainer's global Tweaks folder as `RecompileX-Game-<title ID>.dylib.disabled` (signed by LiveContainer when an app is opened from its list, never loaded by TweakLoader), and the player lists those first; outside LiveContainer the IPA route stays primary. Swiping a game removes it, or hides it where the player cannot write its own bundle. The user wants to revisit the split between routes later; LiveContainer's **Force Sign** after placing the game in the app is the documented fallback. Confirmed on December 19, 2026 that a file-added game plays once signed with the Tweaks tab's signing button (after fixing the Tweaks folder lookup, which TweakLoader's `unsetenv` had hidden); LiveContainer does not sign switched-off tweaks on launch. A way to have the game signed without that tap is open. Still to test: removal of each kind, a launch from a home-screen shortcut, and shared apps, which do not find the app-group Tweaks folder yet.
- **Pages upstream release revision recovery implemented; independent real-asset preflight pending.** The user confirms the website is live. The release commit may be absent from the fork; `build_web.py` fetches the exact trusted AnyPS5 commit into a temporary bare repository, verifies its SHA and AST-parses only. Tests cover malformed revisions, fetch failure, mismatch and cleanup. Use `bash tools/preflight_pages.sh` in WSL for full local assembly. Cloud release/route requests were denied by proxy/network policy; no independent archive or route check is claimed.
- **Third targeted AGC artifact (complete; physical test recorded).** The
  third user-started Codemagic build
  compiled, linked and NID-patched one library with zero failed steps. Its
  archive manifest records source `6a5cb512ce5c9c6ff5042d4c125a688fe92a6132`,
  all 52 recursive submodule revisions and the arm64 iPhoneOS 18.0 / SDK 26.5
  target. The PRX hash and manifest were independently verified. This artifact
  was installed and physically tested; it confirmed the driver reached shader
  creation before the fixed-address conflict. Do not repeat historical
  artifact recovery or start a provider build here.
- **Fourth targeted AGC artifact (built, repackaged and physically validated).** The
  user-started Codemagic build at
  `1665abf6010f38176fbd21bbae5ad5d65d267c79` completed successfully. Its
  verified PRX has 7,289 exports and 21 dependencies. Against the third PRX,
  it adds `_9M1E1rWbprA`
  (`AgcDriver::DriverDetail::RetargetPs5DriverMemory(unsigned long long)`) and
  `_B5UaduP2azc` (`AgcDriver::DriverDetail::DriverMemoryBase()`), removes no
  exports, and retains the same architecture, platform, deployment target,
  SDK, install name and dependency list. Replacement allows only these two
  additional NIDs and rejects any removed, renamed or other added export. The
  original IPA was safely repackaged and installed through LiveContainer. The
  device confirmed runtime relocation at `0x7000400000`, 2 MiB size/alignment
  and `overlapHost=0`. The AGC relocation issue is physically resolved. The
  next issue at that time was Vulkan instance creation; the fifth artifact
  later validated Vulkan initialization and rendered the first frame.
  Preserve this artifact and do not initiate another provider build.
- **Fifth targeted AGC artifact (first frame, Vulkan and presentation physically validated).** The user reports the Ratalaika Games publisher splash filled the display on first launch through LiveContainer on iOS 27.3. The loader omitted unsupported portability enumeration; MoltenVK created the instance/device and a three-image swapchain. Textures, audio resources, menu graphics and fonts loaded through C2 boot. The user later confirmed interactive gameplay through LiveContainer. Preserve the unfolded-launch black-screen report, the portrait upper-left crop and the closed-landscape-before-unfolding workaround. The older libc locale callback crash and missing save-index observation remain historical diagnostics, not the status of the newly confirmed gameplay session.
- **Linux Mach-O inspector hardening (complete).** Regression coverage validates
  platform identifiers, load-command conflicts, export trie and symbol
  handling, CPU/file types, universal bounds and version normalization against
  malformed fixtures and a local real AGC PRX. Preserve IPA
  compatibility/integrity checks and never commit the PRX or downloaded
  archive.
- **Next P0 — fully on-device native recompilation.** The user has now
  confirmed interactive Dreaming Sarah gameplay in tested scenes. Begin the
  intended offline flow in order:
  choose a local PS5 game, recompile x86-64 to native ARM64, link against
  RecompileX libraries, export an unsigned IPA, import/sign through
  LiveContainer, and play. No PC, remote compilation, game upload, JIT,
  interpreter backend or conventional emulation. RxProbe phases A–D and the
  compiler/player architecture below define the staged implementation.
- **RxProbe and signing evidence (Phase A P0, accepted December 16, 2026; kept for history).** The published CoreGraphics correction addresses the prior actual ARM64 link failure for `CGRectGetMidX`/`CGRectGetMidY`; no retry has occurred. The duplicate `-lobjc` warning remains advisory, and Xcode's default Objective-C runtime linkage is preserved. This refinement creates the configured build directory before CMake opens its log and adds a regression for a missing initial directory. The target-scoped Release audit checks the selected SDK version and accepts framework dependencies from either `OTHER_LDFLAGS` or RxProbe's generated Frameworks build phase; unparseable Apple project representations are diagnosed as uncertain, while confirmed missing dependencies and post-link Mach-O mismatches remain fatal. Deployment versions are normalized; an unset Objective-C runtime build setting relies on Xcode's default with an explicit advisory. A separately named `RxProbe-compiled-recovery-not-installable.tar.gz` contains the `.app` tree and source/toolchain/hash/mode provenance; bounded extraction revalidates the app before package-only retry. Provider collection keeps this archive separate from installable IPA/ZIP/manifest deliverables and also retains it with failure diagnostics. Local GCC tests cover fresh build directories, dependency representation, recovery archive round trips, tampering, extraction safety and packaging without recompiling. This Linux workspace cannot run AppleClang, CMake, `xcodebuild -showBuildSettings`, Apple's generated project or physical LiveContainer validation. Do not claim an iOS build result. After independent review and explicit authorization, the smallest next platform check remains the manual RxProbe target (30-minute cap; successful duration not measured); then test fresh challenge export/import/native execution on iPhone. Preserve the user-reported 250-minute monthly Codemagic budget; never send game files, private logs or credentials to a provider.
- **Codemagic native builds.** Keep the manual M2 workflows on trusted
  GitHub main. Preserve the original unsigned IPA and verified ZIP across
  providers. The ZIP resolves the reported Safari installation prompt. The
  libraries workflow now builds the player as well, publishes both player
  artifacts and uses the shared MoltenVK/package helpers. Actual Codemagic
  execution remains user initiated.
- **iOS libraries and Dreaming Sarah.** The fifth targeted AGC artifact is
  physically validated for first-frame rendering and Vulkan presentation.
  The earlier locale callback fix belongs in `libc.prx`; the manual
  `recompilex-libc-library` Codemagic workflow builds `libs_libc` and its
  declared dependencies, skips unrelated FFmpeg only in this guarded targeted
  mode, verifies recursive source/submodule provenance before compilation and
  records replacement binary exports and hashes. The matching local
  baseline/replacement commands accept `--library libc` and enforce exact
  exports, architecture, platform, deployment/SDK, dependencies, install name,
  source ancestry, binary hashes, ZIP integrity and unchanged IPA members.
  Replacing libc does not rebuild `Game.dylib` or the full player. Existing
  AGC and libc replacement records are checked in sequence; a previous entry
  for a library is validated against the current IPA by its latest record.
  The original unsigned IPA must remain untouched. The user later confirmed
  interactive Dreaming Sarah gameplay, but did not identify the exact libc
  artifact revision used in that session. Keep the earlier callback crash as a
  historical diagnostic and do not claim artifact-specific physical
  validation without that provenance.

  The fullscreen diagnostics touch `libSceVideoOut.prx` and
  `libSceAgcDriver.prx`; they are separate from the libc crash fix. A device
  run that needs those new measurements must include those binaries too. Do not
  initiate a remote build here. Keep game files and device logs out of GitHub
  and provider uploads.
- **Fifth-IPA AGC-to-libc replacement.** The baseline generator now preserves
  and verifies every recorded PRX export list. A second historical issue was
  traced to an older replacement-tool version that updated the AGC hash and
  size but left its 7,287-entry export list in the embedded manifest. The
  narrowly scoped recovery accepts only the user-identified AGC binary hash,
  its verified latest replacement provenance, and exactly the two authorized
  added exports. It writes a recovery record and complete 7,289-export list to
  the generated baseline; libc replacement carries that corrected metadata
  forward. The user successfully ran this recovery against the actual fifth
  AGC IPA, verified the full 7,289-entry export list and all 414 bundled PRX
  binaries, and passed artifact ZIP integrity and extracted libc binary
  hash/size checks. The remaining local replacement failure is limited to
  four additive libc exports from the locale callback correction. They are
  traced to internal guest bridge templates and aggregate classification data;
  no existing exports were removed or changed.
  The replacement policy now permits only those four names for libc and still
  rejects all other additions and removals. Regression tests cover them and
  retain the sequential AGC recovery flow. No artifact modification, build or
  full game recompilation is needed. The user can rerun the existing WSL libc
  replacement command if needed. Interactive gameplay is now physically
  validated in tested scenes; exact locale artifact provenance, full playthrough
  and save/load coverage remain open. Holding the iPhone in landscape before
  launch remains the validated fullscreen workaround.
- **WSL local IPA replacement.** The user's WSL checkout is `$HOME/RecompileX`;
  the original unsigned IPA is `/mnt/c/Games/converted/PPSA02929.ipa`. Preserve
  that IPA and write the replacement to a separate filename. Its supplied
  full-library source revision is
  `abb1ee929055b745966af8a4d634b5a0ea01b092`. Extract the selected targeted
  artifact's own manifest and PRX, verify their hash from that manifest, compare actual IPA
  and artifact exports, create the baseline from the supplied source revision,
  and use the same target manifest for replacement. Do not reuse an earlier
  PRX hash or manifest.
- **Native recompilation architecture.** Retain C++ as the reference backend.
  Recompile guest code into native machine code. Prioritize LLVM IR
  recompilation, direct ARM64 generation, and fully offline on-device Mach-O
  generation, supported signing and loading, and LiveContainer compatibility.
  Investigate native execution feasibility thoroughly before concluding that
  platform restrictions prevent it. Do not pursue an interpreter backend or
  conventional emulation. Keep the two-instruction interpreter only as an
  independent diagnostic for checking generated ARM64 instruction data. Do not
  expand it into a general-purpose interpreter.
- **On-device compiler roadmap.** Record and follow phases in strict priority
  after Dreaming Sarah: (A) generate a random native ARM64 challenge, construct
  a Mach-O and package it into a local unsigned IPA template, export/share it,
  then verify generation/package/install/execution as distinct stages;
  (B) import local `Game.dylib` and base RxPlayer IPA, validate them, insert
  the dylib, and export an unsigned IPA using an in-process ZIP library;
  (C) port native symbol resolution and linking from `tools/ios/convert_game.py`,
  initially evaluate in-process LLVM LLD and LLVM APIs, PRX exports, dependency
  order, runtime, install names/rpaths and SDK compatibility; compare outputs
  with Linux reference results; (D) progressively port ELF/extraction, C++
  relinker, Zydis, translator, image generator, Clang/LLVM ARM64 compilation,
  LLD and IPA packaging into native reusable APIs. Replace Python, shell and
  subprocess dependencies and evaluate a redistributable portable compilation
  environment. Retain the Linux pipeline as reference. Keep RxPlayer a
  lightweight separate game app and keep compiler tooling out of game IPAs.
  Measure physical-device footprint, peak memory, storage, time, thermal/battery
  impact, parallelism, incremental cache, checkpoints, cancellation and
  LiveContainer behavior before optimizing. Clearly mark estimates versus
  measured results. Do not let these phases distract from the current P0.
- **GitHub Actions security hardening (preserve).** The audit of all workflow
  files is complete. Preserve full commit-SHA action pins, disabled checkout
  credential persistence, least-privilege permissions, trusted-base handling
  for privileged maintenance workflows, and the `main` guards on the two
  manually dispatched iOS workflows. Do not weaken these protections.
- **Selectable GitHub-hosted macOS runners (complete).** Keep the existing
  GitHub-hosted runner options and defaults. Their actual Xcode builds remain
  unverified until the user initiates a GitHub Actions workflow.
- **Bitrise Build Hub (promising, inactive).** Bitrise support confirmed
  single-job ephemeral VMs, full VM destruction after each job,
  repository-scoped runners and Xcode 26.6. Its shared cache does not enforce
  GitHub branch scoping. The user considers Bitrise a promising long-term
  provider. Record the risk for future review, but do not activate a pool,
  integrate workflows or change runner settings without separate instructions.
  Preserve the completed GitHub Actions security improvements.
- **WarpBuild (discontinued).** The user confirmed it does not support personal
  GitHub accounts. Do not resume this integration investigation unless asked.
- **Unrelated outstanding device work.** The initial guest arena allocation
  correction and independent Release bridge-test investigation are documented
  in [Development status](DEVELOPMENT_STATUS.md). Continue only when additional
  relevant evidence or a related local task is available; do not undertake
  unrelated cleanup.

No CI or provider build is authorized by this task file. Future Codemagic runs
are initiated manually by the user from the dashboard; implementation tasks
must not start them.
