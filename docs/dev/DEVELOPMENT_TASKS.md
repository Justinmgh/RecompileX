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

- **Former account-specific hosted build integration (removed).** Its
  configuration, submission workflow, metadata-only root package manifest and
  provider documentation have been removed. Shared native build scripts,
  existing GitHub Actions workflows, selectable GitHub runner support,
  unsigned IPA packaging and artifact uploads were preserved. Published
  history was not rewritten.
- **P0: Bitrise runner security gate (audit complete; activation pending).**
  Bitrise Build Hub is
  the primary third-party macOS runner option. The connected app, public
  personal-repository model and user-selected GitHub Actions safeguards are
  recorded in [Development status](DEVELOPMENT_STATUS.md). Keep the planned
  `bitrise-macos-arm64` pool disabled until Bitrise confirms per-job isolation,
  workspace cleanup and workflow eligibility controls, and the repository
  configures protection for `.github/workflows/**` and `main`. Personal GitHub
  accounts do not have runner groups, so custom labels and manual dispatch are
  routing/trigger controls, not authorization boundaries. Retain read-only
  public-PR jobs on GitHub-hosted runners. WarpBuild does not support personal
  GitHub accounts and its investigation is discontinued. Codemagic remains a
  secondary independent provider. Do not activate runners, start builds,
  purchase service or upload game files.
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
- **Verify provider security prerequisites.** Ask Bitrise to document the
  runner isolation, teardown/data cleanup, tenant boundaries and controls that
  restrict eligible workflows. In GitHub, verify approval for all external
  contributors, read-only default token permissions and the disabled Actions
  create/approve-PR setting; require review/protection for `main` and workflow
  files before enabling the pool. Gate future Bitrise jobs with a GitHub
  Environment requiring the repository owner's approval. The 14-day Bitrise
  trial expires 2026-12-28.
