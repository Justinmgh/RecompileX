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

- **Retest Dreaming Sarah on iPhone.** When device evidence arrives, compare
  the arena diagnostics and guest progress with the original direct mapping failure.
- **Verify the synthetic Mach-O probe on iPhone.** When a physical device run
  is available, record generation, signing, loading and execution results,
  including the last observed stage if the run stops.
