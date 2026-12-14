# Development tasks

The Game Troubleshooting and Development ChatGPT project maintains the routine
development instructions in this file on `icbto09/RecompileX` main. Before
starting work, Codex fetches the latest published branch and reads this file.
The project can give each task a short title, its priority and the result that
would establish completion.

Published tasks carry the user's standing authorization for routine development
within the repository rules and the user's restrictions. Validate locally,
check workflow triggers and include `[skip ci]` in commits. Push only by
fast-forward. CI builds require separate explicit user authorization.
Keep game files, credentials, secrets and private transcripts out of uploads.

Codex records progress by task title at each meaningful milestone and before
pausing for user input. Include validation results, relevant commits and any
evidence or decision needed to continue in [Development status](DEVELOPMENT_STATUS.md).

## Current tasks

- **Expo EAS Build provider for RxProbe (configuration finalized).** Keep
  GitHub as the source of truth, use Expo's `macos-medium` worker and a
  documented macOS/Xcode image, and build/package an unsigned IPA without
  Apple signing credentials or React Native dependencies. The project is
  linked as `nw09s-team/recompilex-rxprobe` with EAS ID
  `9fcba341-31d7-42bb-95c3-72108b47d805`. Preserve manual-only triggers. The
  implementation and local configuration checks are complete; do not run a
  build. A user must initiate the first provider build and verify the IPA.
  Expo's Build-from-GitHub UI requires a prior successful CLI-initiated build
  for that platform; document both manual paths and this prerequisite in
  [Development status](DEVELOPMENT_STATUS.md).
- **GitHub Actions Linux EAS submission (implementation complete).** Use only
  `workflow_dispatch` on `ubuntu-latest`, check out the selected published
  revision, install pinned EAS CLI 28.3.1 and submit the `rxprobe-unsigned`
  iOS profile with `EXPO_TOKEN`, `--non-interactive` and `--no-wait`. Exclude
  game data, private logs, credentials and generated outputs from the EAS
  source archive. Document how to create and configure the token. The user must
  add the repository secret and start the first run; do not dispatch it here.
- **Selectable macOS workflow runners (implementation complete).** Both manual
  iOS workflows now offer `macos-15`, `macos-26`, `macos-15-intel` and
  `macos-26-intel`, with `macos-15` as the default. Host tools use the runner's
  native architecture while the iOS target remains ARM64. Cache keys include
  relevant toolchain and dependency versions, the options and selection
  procedure are documented, and same-ref cancellation groups were removed.
  Local checks passed; actual macOS/Xcode build verification remains open and
  requires the user to initiate `workflow_dispatch`.
- **P0: Fix ARM64 guest `va_list` formatting crash.** Audit explicit guest
  formatting and scanning APIs, keep native variadic calls on the host ABI,
  add mixed register and stack argument regression coverage, and validate
  locally without dispatching CI. After publication, retest the new libc on an
  iPhone using the Dreaming Sarah repro.
- **RxProbe unsigned IPA verification.** The manual packaging workflow is
  implemented and locally validated, with a selectable macOS runner. A user
  must initiate its `workflow_dispatch` run; then verify the unsigned IPA on a
  physical iPhone. Do not dispatch it autonomously.
- **Retest Dreaming Sarah on iPhone.** When device evidence arrives, compare
  the arena diagnostics and guest progress with the original direct mapping failure.
- **Verify the synthetic Mach-O probe on iPhone.** When a physical device run
  is available, record generation, signing, loading and execution results,
  including the last observed stage if the run stops.
