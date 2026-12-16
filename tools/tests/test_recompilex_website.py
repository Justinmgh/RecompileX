#!/usr/bin/env python3
import pathlib
import re
import urllib.parse
import sys

root = pathlib.Path(__file__).resolve().parents[2]
site = root / "website"
page_path = site / "index.html"
style_path = site / "site.css"
html = page_path.read_text(encoding="utf-8")
css = style_path.read_text(encoding="utf-8")

if '<meta name="viewport" content="width=device-width, initial-scale=1">' not in html:
    sys.exit("website is missing a responsive viewport declaration")
if "@media (max-width: 700px)" not in css or "@media (max-width: 380px)" not in css:
    sys.exit("website is missing mobile layout breakpoints")
if "Recompile locally." not in html or "Play natively." not in html:
    sys.exit("website is missing the official RecompileX tagline")
if "not a complete playthrough" not in html or "save/load persistence have not been validated" not in html:
    sys.exit("website overstates the Dreaming Sarah compatibility milestone")
if "the fully offline, on-device compiler" not in html.lower():
    sys.exit("website does not distinguish the on-device goal from completed features")
if "boykopovar and the AnyPS5 contributors" not in html:
    sys.exit("website is missing upstream attribution")
if "AnyPS5 compatibility tables, progress statistics and achievements belong to the upstream project" not in html:
    sys.exit("website does not separate upstream compatibility claims")
if re.search(r"<script\b|googletagmanager|google-analytics|plausible\.io|cloudflareinsights|facebook\.net/tr", html, re.IGNORECASE):
    sys.exit("website contains a script or tracking integration")

ids = set(re.findall(r'\bid="([^"]+)"', html))
local_paths = {"/"}
for reference in re.findall(r'\b(?:href|src)="([^"]+)"', html):
    parsed = urllib.parse.urlsplit(reference)
    if parsed.scheme or parsed.netloc:
        continue
    if parsed.path == "":
        if parsed.fragment and parsed.fragment not in ids:
            sys.exit(f"website has a broken in-page link: {reference}")
        continue
    if parsed.path in {"./converter/", "./progress.html", "./history.html"}:
        continue
    resolved = (page_path.parent / urllib.parse.unquote(parsed.path)).resolve()
    if site.resolve() not in resolved.parents and resolved != site.resolve():
        sys.exit(f"website path escapes its static directory: {reference}")
    if not resolved.is_file():
        sys.exit(f"website asset is missing: {reference}")
    local_paths.add("/" + urllib.parse.quote(resolved.relative_to(site).as_posix()))

preview_url = "https://icbto09.github.io/RecompileX/assets/social-preview.png"
if preview_url not in html or not (site / "assets/social-preview.png").is_file():
    sys.exit("website social preview metadata is missing its local asset")

print(f"RecompileX website checks passed: {len(local_paths)} local paths, responsive breakpoints, project claims and attribution")
