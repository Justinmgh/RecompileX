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

The first RecompileX deployment has an explicit `workflow_dispatch` checkbox,
`deploy_recompilex_website`. It defaults off. A push, release, schedule or
progress update does not enable the homepage for the first deployment. After
a user manually deploys the integrated site, the homepage carries a layout
marker. Later runs of the existing push, daily schedule, published-release,
successful Release workflow-completion, manual-dispatch and `pages-progress`
auto-dispatch paths check that marker and preserve the integrated artifact.
The layout check fails closed on network errors rather than publishing the
legacy layout over a live RecompileX site. A 404 is treated as a first
deployment. `pages-progress.yml` still dispatches only when its generated
progress changes.

The lowest-maintenance and lowest-cost design is to reuse the current Ubuntu
Pages job, release download, artifact upload, deploy job and full-SHA-pinned
Actions. It adds no runner, hosted provider, native build or deployment
permission. Existing workflow permissions remain `contents: read` for build
and `contents: read`, `pages: write`, `id-token: write` for deployment. No
workflow was dispatched during this integration work.

The homepage source and local assets do not fetch release artifacts. The
converter still needs a matching upstream `web-<tag>.zip` and Linux/Windows
PRX archives; `tools/build_web.py --release` checks their GitHub-published
SHA-256 digests and release revision. The artifact assembler independently
checks the converter file set, both library hashes, archive contents, source
revision and local routes. If an upstream asset is missing or invalid, the
Pages job fails before artifact upload and deploy, leaving the currently
published Pages site in place. This failure path is covered by the existing
release tests and the new assembly checks. The live upstream converter also
remains at https://boykopovar.github.io/AnyPS5/.

## Manual deployment

Deployment remains pending. To authorize the first integrated deployment,
open **Actions → Pages → Run workflow**, select `main`, check
**Include the RecompileX homepage and keep the converter under /converter/**,
and start the workflow. This task did not run or dispatch it. The operator
needs repository permission to run workflows and the repository's Pages
environment must remain enabled. No additional credential or release upload
is needed; missing upstream release assets are reported by the workflow and
prevent deployment. The configured Cloud sandbox could not reach the public
GitHub release API, so current upstream release availability was not confirmed
here. The equivalent CLI command, for an authenticated account with workflow
dispatch permission, is:

```bash
gh workflow run pages.yml --ref main -f deploy_recompilex_website=true
```

The previously configured `GH_TOKEN` was reported invalid, so the web UI is
the available manual path unless GitHub CLI authentication is repaired.
