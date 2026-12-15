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

## Authorized Git recovery

If standard Git transport fails at the managed proxy, use the sandbox's
authorized elevated read-only fetch, requesting tool approval when prompted:
`git fetch origin main`. Inspect HEAD, remotes, status and ancestry first; then
fast-forward only if local work is an ancestor of fetched `origin/main`. Never
reset or discard unique commits or edits to recover repository access.

## Current tasks

- **P0 native player and Dreaming Sarah proof of concept.** The iOS 27.3
  LiveContainer run reaches savedata discovery, SAVEDATA00 mount/unmount and
  `sceAgcCreateShader`; prior guest arena and variadic-argument fixes remain
  effective. The latest report is `EXC_CRASH/SIGABRT` on thread 13 in
  `MapDriverMemory()`. It requests `0xee0000000` for 2 MiB at 2 MiB alignment,
  then the arena returns `0x7000400000`. `0xee0000000` lies inside the arena's
  deliberately excluded interval `[0x7ffffc000, 0x1000000000)`. The logged
  `overlapHost=1` combines host mappings with this reserved interval, so it
  does not establish whether those exact pages also have an OS mapping.
  Source inspection confirms that the prior Apple address was a host-side
  relocation assumption: shader table-call constants already pass through
  `RetargetPs5DriverMemory`, and the static-table API returns the driver's
  mapped table pointer. The current source now allocates the 2 MiB AGC block
  from the guest arena at 2 MiB alignment, initializes the FS table and
  routines relative to that address, and rebases PS5 driver pointers in shader
  instructions and copied user-data registers to the runtime allocation. The
  prepared invocation owns copied user data, so guest register storage is not
  modified and relocated spans remain valid. This preserves guest/host pointer
  identity and avoids replacing any occupied mapping. The third targeted
  artifact was installed and physically tested; its diagnostics exposed the
  fixed-address conflict before shader creation completed. The fourth targeted
  build from `1665abf6010f38176fbd21bbae5ad5d65d267c79` completed and its
  archive, manifest and PRX hash were independently verified. Local replacement
  tooling now accepts only its two additive relocation-helper NIDs while
  requiring every baseline export to remain present. Physical validation of
  this fourth artifact is pending. Regression assertions cover
  the reserved base, alignment, full-range accessibility, runtime and boundary
  translation, user-data pointer bounds and consistency, FS-table consistency,
  and literal plus user-data-sourced shader table dispatch. Production changes
  are confined to `libSceAgcDriver`; the targeted workflow can rebuild only
  `libSceAgcDriver.prx`. Reuse the existing
  `Game.dylib` and other compatible IPA members. Local CMake/Vulkan execution
  and physical validation are pending. The fourth user-started Codemagic build
  has completed; install its repackaged PRX through LiveContainer before
  marking the fix complete. Preserve
  input, audio, UIKit/SDL functionality and earlier memory fixes. Duplicate
  SDL Objective-C class warnings remain a separate investigation.
- **Third targeted AGC artifact (complete; physical test recorded).** The
  third user-started Codemagic build
  compiled, linked and NID-patched one library with zero failed steps. Its
  archive manifest records source `6a5cb512ce5c9c6ff5042d4c125a688fe92a6132`,
  all 52 recursive submodule revisions and the arm64 iPhoneOS 18.0 / SDK 26.5
  target. The PRX hash and manifest were independently verified. This artifact
  was installed and physically tested; it confirmed the driver reached shader
  creation before the fixed-address conflict. Do not repeat historical
  artifact recovery or start a provider build here.
- **Fourth targeted AGC artifact (built; replacement tooling updated).** The
  user-started Codemagic build at
  `1665abf6010f38176fbd21bbae5ad5d65d267c79` completed successfully. Its
  verified PRX has 7,289 exports and 21 dependencies. Against the third PRX,
  it adds `_9M1E1rWbprA`
  (`AgcDriver::DriverDetail::RetargetPs5DriverMemory(unsigned long long)`) and
  `_B5UaduP2azc` (`AgcDriver::DriverDetail::DriverMemoryBase()`), removes no
  exports, and retains the same architecture, platform, deployment target,
  SDK, install name and dependency list. Replacement allows only these two
  additional NIDs and rejects any removed, renamed or other added export. The
  original IPA is not mounted in this workspace; the WSL diagnostic below
  compares its actual exports before replacement. Preserve the completed
  artifact and do not initiate another provider build.
- **Linux Mach-O inspector hardening (complete).** Validate platform identifiers, load
  command conflicts, export trie and symbol handling, CPU/file types, universal
  bounds and version normalization against malformed fixtures and the local
  recovered AGC PRX. Preserve IPA compatibility/integrity checks and never
  commit the PRX or downloaded archive.
- **Next P0 — fully on-device native recompilation.** Start only after the
  user confirms Dreaming Sarah is playable. The intended offline flow is:
  choose a local PS5 game, recompile x86-64 to native ARM64, link against
  RecompileX libraries, export an unsigned IPA, import/sign through
  LiveContainer, and play. No PC, remote compilation, game upload, JIT,
  interpreter backend or conventional emulation. RxProbe phases A–D and the
  compiler/player architecture below define the staged implementation.
- **RxProbe and signing evidence (deprioritized, preserve).** Physical testing
  through LiveContainer confirms the scene-based UI works, the bundled native
  reference loads and returns 42, and on-device generation produces a native
  ARM64 Mach-O whose expected random challenge and ad hoc CodeDirectory hashes
  independently verify. Direct `dlopen` of that generated dylib fails with
  `code signature invalid`, errno 1. Platform trust/signing enforcement is the
  leading explanation, but Mach-O/signature defects are not fully excluded.
  Prioritize unsigned IPA export and LiveContainer signing; do not spend
  significant effort on runtime signing unless the IPA route fails. Preserve
  all existing RxProbe diagnostics. The two-instruction interpreter remains
  only an instruction-data diagnostic.
- **Codemagic native builds.** Keep the manual M2 workflows on trusted
  GitHub main. Preserve the original unsigned IPA and verified ZIP across
  providers. The ZIP resolves the reported Safari installation prompt. The
  libraries workflow now builds the player as well, publishes both player
  artifacts and uses the shared MoltenVK/package helpers. Actual Codemagic
  execution remains user initiated.
- **iOS libraries and Dreaming Sarah.** The fourth targeted artifact is
  already built from the reviewed relocation implementation. Do not dispatch
  another build from this session. It configures a fresh iOS build tree and
  builds only
  `libSceAgcDriver.prx` plus CMake-declared
  dependencies. It skips the unrelated FFmpeg build only in this explicitly
  guarded AGC-only mode; it still rebuilds host tools and the generated AGC
  shader compiler. It does not build/package the player or the other 413 PRXs.
  Generate a baseline manifest from the full build revision that produced the
  existing Dreaming Sarah IPA, then use
  `tools/ios/replace-ios-library-in-ipa.py` to replace the AGC PRX. The tool
  requires matching source/submodule provenance, arm64 iPhoneOS/deployment,
  dependencies and install name; every baseline export must remain and only
  the two relocation-helper NIDs above are allowed as additions. It checks ZIP integrity and preserves
  `Game.dylib`, player, runtime and all other IPA members byte-for-byte. A
  historical IPA with no embedded build manifest needs its source revision
  from the producing Codemagic build record. If this provenance or ABI check
  fails, use the full **RecompileX iOS libraries** workflow as fallback and
  regenerate the title IPA with `tools/ios/convert_game.py`. Force the native
  iPhoneOS SDK and reject Mac Catalyst/simulator targets. Install through the
  chosen LiveContainer path and record first-frame, guest-start and playability
  results. Keep game files and device logs out of GitHub and provider uploads.
- **WSL local IPA replacement.** The user's WSL checkout is `$HOME/RecompileX`;
  the original unsigned IPA is `/mnt/c/Games/converted/PPSA02929.ipa`. Preserve
  that IPA and write the replacement to a separate filename. Its supplied
  full-library source revision is
  `abb1ee929055b745966af8a4d634b5a0ea01b092`. Extract the fourth artifact's own
  manifest and PRX, verify their hash from that manifest, compare actual IPA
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
