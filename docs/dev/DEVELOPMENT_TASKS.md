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

- **P0 native player and Dreaming Sarah proof of concept.** Dreaming Sarah
  reached AGC shader creation on iOS 27.3 through LiveContainer
  after native ARM64 execution. Guest arena setup, direct mapping at
  `0x7000000000` (length/alignment `0x10000`), save-data search, SAVEDATA00
  mount/unmount and the guest-aware `vsnprintf` fix succeeded. The current
  crash is an uncaught exception in `MapDriverMemory`: “the AGC driver memory
  was not mapped at its fixed address,” on thread 13. Inspect the 2 MiB fixed
  mapping at the Apple retargeted address, its flags/protection, arena and host
  mapping conflicts, guest address translation and downstream CPU/shader/GPU
  address use. The Apple mapping now claims the exact location through
  `GuestArena` and commits it over the arena's inaccessible reservation, with
  requested/candidate address, range, protection, alignment and error
  diagnostics. The AGC FS-table regression now verifies the full fixed region
  is accessible. This correction was reviewed and approved, then published in
  `5c11eb208e16c34c95effa365b7fb1c037d6f491`; its local build/test and iPhone
  validation remain pending. Use the targeted Codemagic library workflow and
  replace only `libSceAgcDriver.prx` in the existing Dreaming Sarah IPA when its
  baseline revision and artifact metadata validate. Keep the full build as a
  fallback. Continue auditing neighboring fixed-address assumptions and
  validate the Apple mapping on device before calling the correction complete.
  Preserve input, audio, UIKit/SDL functionality and prior arena/va_list fixes.
  Do not suppress the exception, fake a successful mapping or special-case a
  title. The acceptance criterion is user-confirmed rendering and functional
  input during native gameplay on the physical iPhone through LiveContainer.
  Check whether the existing `Game.dylib` and libraries can be reused before
  another build. Duplicate SDL Objective-C class warnings are a separate
  outstanding investigation.
- **Recover the first targeted AGC artifact.** The downloaded Codemagic archive
  passed ZIP integrity and contains the 17,612,488-byte
  `libSceAgcDriver.prx` (SHA-256
  `2483cb8e9ed2cfcaf5f0fde722bc2bc12692f77f1612d373f8f0db06ee9bab08`), logs
  and a summary recording one successful build/NID patch and zero failed
  build steps. Its manifest is missing because the manifest parser stripped
  Git's initialized-submodule marker. Recover a manifest only after obtaining
  the exact Codemagic source revision, recursive submodule commits and
  initialization evidence, SDK path/version and deployment settings. Never
  infer these from current `main`; distinguish binary-inspected facts from
  build-record provenance. If the provenance cannot be verified, a targeted
  rebuild remains necessary before IPA replacement.
- **Linux Mach-O inspector hardening.** Validate platform identifiers, load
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
- **iOS libraries and Dreaming Sarah.** First manually run Codemagic's
  **RecompileX AGC iOS library** workflow at current `main`. It configures a
  fresh iOS build tree and builds only `libSceAgcDriver.prx` plus CMake-declared
  dependencies. It skips the unrelated FFmpeg build only in this explicitly
  guarded AGC-only mode; it still rebuilds host tools and the generated AGC
  shader compiler. It does not build/package the player or the other 413 PRXs.
  Generate a baseline manifest from the full build revision that produced the
  existing Dreaming Sarah IPA, then use
  `tools/ios/replace-ios-library-in-ipa.py` to replace the AGC PRX. The tool
  requires matching source/submodule provenance, arm64 iPhoneOS/deployment,
  exports, dependencies and install name; it checks ZIP integrity and preserves
  `Game.dylib`, player, runtime and all other IPA members byte-for-byte. A
  historical IPA with no embedded build manifest needs its source revision
  from the producing Codemagic build record. If this provenance or ABI check
  fails, use the full **RecompileX iOS libraries** workflow as fallback and
  regenerate the title IPA with `tools/ios/convert_game.py`. Force the native
  iPhoneOS SDK and reject Mac Catalyst/simulator targets. Install through the
  chosen LiveContainer path and record first-frame, guest-start and playability
  results. Keep game files and device logs out of GitHub and provider uploads.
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
- **Bitrise Build Hub (on hold).** Wait for the user's pending Bitrise support
  response. Do not continue integration, configure a machine pool or add
  workflow options until the user provides new instructions. Preserve the
  completed GitHub Actions security improvements.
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
