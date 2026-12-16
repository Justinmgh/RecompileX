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

The development review also serves the site over loopback and checks the
actual GitHub Pages repository route and narrow/mobile and desktop browser
viewports. No preview server or browser is exposed publicly.

## Existing GitHub Pages deployment

The repository already has an active Pages deployment. `.github/workflows/pages.yml`
builds the existing WebAssembly converter and publishes its libraries,
progress pages, history, badges and input mapper from `build-wasm/web`.
`.github/workflows/pages-progress.yml` may dispatch that deployment when
progress changes. Those workflows are unchanged; this website work does not
dispatch or enable a deployment.

Because the existing Pages workflow publishes a different site at the same
root URL, `website/` is prepared as a separate source directory and is not yet
live at the requested URL. Do not point Pages directly at `website/` and
discard the converter output. After separate authorization to integrate and
deploy the project website, update the existing Pages artifact assembly to:

1. Preserve the existing converter bundle and its matching WebAssembly and
   library release assets under a `/converter/` route, keeping their relative
   file layout intact.
2. Keep the generated progress, history, badge and input-mapper routes
   available, and link to the converter from the new home page.
3. Copy `website/` to the Pages artifact root, retaining its `assets/`
   directory and relative paths.
4. Keep the deployment permissions minimal and all GitHub Actions pinned to
   verified full commit SHAs. Do not add deploy triggers or dispatch Pages
   without explicit authorization.

The public homepage is therefore not claimed to be deployed until those
changes and a user-authorized Pages run are complete. The AnyPS5 web converter
also remains available at its existing upstream URL:
https://boykopovar.github.io/AnyPS5/.
