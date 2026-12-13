# RecompileX development status

**2026-12-13 · Environment setup · Local main**

The checkout supports Git comparisons and local Python tests. Three dependencies
remain unavailable. Full builds and hardware graphics validation are unverified.

## Current development objectives

Establish a reproducible baseline for Codex and the Game Troubleshooting and
Development ChatGPT project. Keep application code unchanged during setup.

Update this document at each meaningful milestone and before pausing for user
input. Refresh the date, revisions, validation scope, open tasks and decisions.
Keep raw logs and investigation notes out of the repository.

## Environment configuration and limitations

| Component | Verified configuration |
| --- | --- |
| Linux checkout | `/workspace/RecompileX-main` on `main`, tracking `origin/main` |
| Local tools | Git 2.56.1, Python 3.12.14, GNU C++ 14.2.0 |
| Isolated tools | `source /workspace/RecompileX-venv/bin/activate` enables CMake and CTest 3.31.10 and Ninja 1.13.2 |
| Build directory | `/workspace/RecompileX-build-relinker`, Release, Ninja, `ANYPS5_RELINKER_ONLY=ON`, `BUILD_TESTING=ON` |
| Graphics | No `/dev/dri` or standard Vulkan explicit-layer directory detected. Hardware and validation-layer support remain unverified. |

## Repository checkout results

The initial `work` checkout was clean and had no initialized submodules. A separate
clone of `icbto09/RecompileX` matched `origin/main` at `2cc094a709` with 59,297
reachable commits and non-shallow history. Both working trees were clean after setup.

| Warning or condition | Significance |
| --- | --- |
| Sandbox could not reach the proxy for Git and GitHub CLI reads | Approved Cloud network access restored fetches and read access to upstream pull requests. |
| HTTP 403 from `gitlab.freedesktop.org` for Cairo and Pixman and from `chromium.googlesource.com` for libyuv | The recursive update stopped after a Cairo retry. A separate update checked out the other 38 of 41 top-level dependencies at their pins. The full dependency set is incomplete. |
| Shallow submodule checkouts | All 48 initialized modules, including nested dependencies, matched their pins. Older dependency history may require another fetch. |
| QuickJS skipped nested `test262` | Its configuration sets `update = none`. This is intentional and independent of the three network failures. |
| pip disabled its unwritable cache and initially found no matching CMake distribution | Installation succeeded without caching through the approved proxy. No tool version change was needed. |

## Completed work and relevant commit references

- Verified the fork baseline at `2cc094a709` and fetched `boykopovar/AnyPS5`
  as `upstream` at `71b18306c5`. Their merge base was `c8c96b4f74`.
- At those revisions the fork had 37 unique commits and upstream had 1,599.
  No merge or rebase was performed.
- Configured the relinker test tree and established this status document.
  No application source changes were made.

## Architectural decisions and rationale

The dedicated checkout preserves the original `/workspace/RecompileX` worktree.
Keeping tools and build outputs outside the source tree isolates generated files.
The relinker-only configuration permits local checks without graphics hardware
or the missing dependencies. Application architecture remains unchanged.

## Local validation and test results

| Check | Result |
| --- | --- |
| CMake configuration | Succeeded. The optional `ANYPS5_CXX_ZERO_INIT_PADDING_BITS` probe failed, so CMake omitted `-fzero-init-padding-bits=all`. |
| CTest discovery | 1,270 tests registered. Discovery does not establish that they pass. |
| Python smoke tests | `validate_patch_catalog` and `patch_advisor_unit` both passed on setup and recheck. |
| `python3 tools/check_conventions.py` | Failed against `upstream/main` before this document was added. The baseline has six `extension`, two `debt-file`, one `env-reference` and one `system-dependency` error. |
| Documentation change | Passed against `origin/main`. The upstream comparison reproduced exactly the ten baseline errors. |

The application build, full test suite and GPU tests have not run.
Follow [AGENTS.md](../../AGENTS.md) and the [build instructions](BUILD.md)
for change-specific checks. Check function overlap before implementation and
branch overlap before opening a pull request.

## Known issues and outstanding tasks

1. Restore access to both blocked hosts before retrying recursive initialization.
   Verify all required pins before attempting a full build.
2. Review the ten existing convention errors separately from documentation work.
3. For graphics work, provide a GPU and a Vulkan validation layer matching
   the header pin (at least 1.4.335 here). Compare focused tests and validation
   messages on the baseline and change using the same machine and GPU.

## Pending user decisions and authorizations

- The status document is local. Sharing through GitHub requires push authorization
  and a review of workflow triggers. A separate ChatGPT project cannot read a
  local commit through GitHub until it is published.
- Network policy changes for the two blocked hosts remain pending.
- CI requires explicit authorization. Use `[skip ci]` where supported and safe.
  Never upload game files, credentials, secrets or private conversation transcripts.
