# RecompileX project website

The static project website is maintained in `website/`. It has no build
framework, JavaScript runtime, remote font, analytics, tracking pixel or
third-party asset dependency. Its images, stylesheet and favicon are local.
The site is designed for
`https://icbto09.github.io/RecompileX/`; its internal asset paths are relative
so they also work under GitHub Pages' repository base path.

## Review locally

From the repository root, run:

```bash
python3 -m http.server 8000 --directory website
```

Open `http://127.0.0.1:8000/`. The website regression test checks local link
targets, required content, attribution, privacy constraints and responsive
breakpoints:

```bash
python3 tools/tests/test_recompilex_website.py
```

The integrated artifact is assembled and checked with:

```bash
python3 tools/prepare_pages.py --artifact build-wasm/web --website website
python3 tools/tests/test_pages_artifact.py
```

## GitHub Pages artifact and deployment

The existing `.github/workflows/pages.yml` remains the sole Pages publisher.
It builds the release converter and matching libraries, creates the progress,
history and badge resources, stages the input mapper, uploads one Pages
artifact and deploys it. `tools/prepare_pages.py` integrates the homepage into
that artifact: the homepage and `assets/` occupy the root, the converter stays
intact under `/converter/`, and progress, history, badges and `input-mapper/`
stay at their existing routes. Only the converter's two progress links change
to `../progress.html` and `../history.html`; its worker, WebAssembly module,
release manifest and library URLs retain their relative layout.

GitHub still classifies `icbto09/RecompileX` as a fork of `boykopovar/AnyPS5`.
The first manually authorized Pages run, #5 at commit
`d89ac6542116ef8f122782f43007cd1524a67039`, completed with both `pages` and
`deploy` skipped. The inherited `!github.event.repository.fork` job condition
rejected the repository before checkout or artifact assembly. The workflow-run
record confirms this result.

The corrected policy is deterministic and manual-only for RecompileX. Its
Pages job runs only when the repository is exactly `icbto09/RecompileX`, the
event is `workflow_dispatch`, and the `deploy_recompilex_website` checkbox is
true. The checkbox remains required and defaults to false. Push, schedule,
release and workflow-completion events skip the Pages job before runner
allocation; a manual run without the checkbox also skips. The artifact
assembly step has the same repository, event and checkbox guard. There is no
live-page marker or automatic layout detection. RecompileX's `pages-progress`
job is explicitly excluded and cannot dispatch Pages automatically. Other
forks remain blocked, while the existing non-fork upstream Pages policy and
its success check for `workflow_run` remain intact. No repository fork or
parent setting is changed.

The lowest-maintenance and lowest-cost design is to reuse the current Ubuntu
Pages job, release download, artifact upload, deploy job and full-SHA-pinned
Actions. It adds no runner, hosted provider, native build or deployment
permission. Existing workflow permissions remain `contents: read` for build
and `contents: read`, `pages: write`, `id-token: write` for deployment.
Automatic website updates are intentionally disabled for RecompileX until the
user separately authorizes them.

The homepage source and local assets do not fetch release artifacts. The
converter still needs a matching upstream `web-<tag>.zip` and Linux/Windows
PRX archives; `tools/build_web.py --release` checks their GitHub-published
SHA-256 digests and release revision. The artifact assembler independently
checks the converter file set, both library hashes, archive contents, source
revision and local routes. If an upstream asset is missing or invalid, the
Pages job fails before artifact upload and deploy, leaving the currently
published Pages site in place. This failure path is covered by the existing
release tests and the new assembly checks. The current AnyPS5 release is
`v0.1.6`; the required `web-v0.1.6.zip`, `prx-linux-v0.1.6.zip` and
`prx-windows-v0.1.6.zip` assets are published and the converter release is
available. Their published SHA-256 digests are:

| Asset | SHA-256 |
| --- | --- |
| `web-v0.1.6.zip` | `68cb32f6dce742f0f8a3df4b237657e391116bc5d75d30213e2308a0336db020` |
| `prx-linux-v0.1.6.zip` | `70b9aeb3e684cff8cf56909214974fcf053f6d60324a76473b45bc62aabe2b7c` |
| `prx-windows-v0.1.6.zip` | `9d954b01ef723e7b07be51cae78285b6cdaf171665845af9aded1f7f218e3a0a` |

The failed Pages run showed that a release's source revision may be absent
from the fork checkout. `build_web.py` now retrieves only that exact commit
from the fixed upstream URL into a temporary bare repository, verifies the
commit ID and parses `WEB_FILES` with AST; downloaded code is never executed,
and RecompileX refs are unchanged. Run `bash tools/preflight_pages.sh` from
the repository root to mirror release download, progress, mapper, history and
homepage assembly locally. It never uploads or deploys. It reports the stage
that fails. Run `bash tools/preflight_pages.sh /tmp/rx-pages` to retain the
assembled artifact for inspection.

The preflight mirrors all local Pages assembly steps: matching converter and
library release retrieval, progress/open-PR estimate handling, mandatory
shader-source scan, mapper staging, history generation and website assembly.
The workflow's read-only `GITHUB_TOKEN` is needed for authenticated GitHub API
requests in Actions; in WSL, export a token with public repository read access
as both `GITHUB_TOKEN` and `GH_TOKEN` if rate limits require it. No Pages
upload/deploy action is part of the script. The workflow itself additionally
uploads the assembled artifact and deploys it using the existing minimal Pages
permissions; those hosted steps are not exercised by local preflight.

The checkout supports offline tests for source revision retrieval, including
malformed IDs, failed fetch, commit mismatch and temporary-directory cleanup.
Cloud GitHub requests remain blocked by the managed proxy on port 8080, so the
published release download and complete real-asset preflight must still be
run from WSL. Passing synthetic assembly tests is not deployment validation.

The live upstream converter also remains at
https://boykopovar.github.io/AnyPS5/.

## Manual deployment

Deployment remains pending. Before running it, verify the repository's Pages
settings use **Build and deployment → GitHub Actions**. GitHub repository
metadata currently reports `has_pages: false`; the read-only connector cannot
access the restricted Pages settings endpoint, so that setting could not be
confirmed here. Then authorize the manual deployment by:

1. Opening **Actions → Pages → Run workflow**.
2. Selecting `main` and checking **Include the RecompileX homepage and keep
   the converter under /converter/**.
3. Starting the workflow.

The checkbox is required for every RecompileX Pages run. Automatic Pages
updates remain disabled unless the user separately authorizes changing that
policy. The action requires repository permission to run workflows. The
previously configured `GH_TOKEN` is invalid, so use the GitHub web UI unless
CLI authentication is repaired. The equivalent command, for an authenticated
account with workflow-dispatch permission, is:

```bash
gh workflow run pages.yml --ref main -f deploy_recompilex_website=true
```

This correction was not dispatched. Existing release-integrity checks remain
in force, and current matching release artifacts are available.
