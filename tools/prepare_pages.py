import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import sys
import tempfile
from html.parser import HTMLParser
from urllib.parse import unquote, urlsplit
import zipfile

from build_web import release_web_files

PAGES_LAYOUT_MARKER = '<meta name="recompilex-pages-layout" content="home-converter-v1">'
PROGRESS_FILES = (
    "progress.json",
    "progress.svg",
    "progress.html",
    "history.json",
    "history.svg",
    "history.html",
    "badge-libraries.svg",
    "badge-shaders.svg",
    "badge-shaders-gfx1013.svg",
    "badge-week.svg",
)
MAPPER_FILES = (
    "index.html",
    "styles.css",
    "app.js",
    "mapping.js",
    "keys.js",
    "capture.js",
    "validation.js",
    "i18n.js",
    "dropdown.js",
)
MAX_ARCHIVE_BYTES = 512 * 1024 * 1024
MAX_ARCHIVE_FILES = 4096


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON field {key!r}")
        result[key] = value
    return result


def sha256_file(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def read_json(path, label):
    try:
        return json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=unique_object)
    except (OSError, UnicodeDecodeError, json.JSONDecodeError, RecursionError, ValueError) as error:
        raise ValueError(f"invalid {label}: {error}") from error


def tree_files(root):
    if root.is_symlink() or not root.is_dir():
        raise ValueError(f"not a regular directory: {root}")
    files = set()
    for path in root.rglob("*"):
        if path.is_symlink():
            raise ValueError(f"symbolic links are not supported: {path.relative_to(root)}")
        if path.is_dir():
            continue
        if not path.is_file():
            raise ValueError(f"special files are not supported: {path.relative_to(root)}")
        files.add(path.relative_to(root).as_posix())
    return files


def validate_library_archive(path, platform, asset):
    if (type(asset.get("size")) is not int or asset["size"] <= 0
            or type(asset.get("expandedBytes")) is not int or asset["expandedBytes"] <= 0
            or not isinstance(asset.get("sha256"), str)
            or not re.fullmatch(r"[0-9a-f]{64}", asset["sha256"])):
        raise ValueError(f"invalid {platform} library metadata")
    expected_path = f"libraries/{platform}-{asset['sha256']}.zip"
    if asset.get("path") != expected_path:
        raise ValueError(f"invalid {platform} library path")
    if path.stat().st_size != asset["size"]:
        raise ValueError(f"{platform} library size does not match its manifest")
    digest = sha256_file(path)
    if digest != asset["sha256"]:
        raise ValueError(f"{platform} library hash does not match its manifest")
    try:
        with zipfile.ZipFile(path) as archive:
            entries = archive.infolist()
            if not entries or len(entries) > MAX_ARCHIVE_FILES:
                raise ValueError(f"invalid {platform} library archive entry count")
            if any(entry.flag_bits & 1 for entry in entries):
                raise ValueError(f"encrypted {platform} library archive")
            if any(entry.compress_type not in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED) for entry in entries):
                raise ValueError(f"unsupported compression in {platform} library archive")
            names = {}
            runtimes = []
            expanded = 0
            for entry in entries:
                name = entry.filename
                parts = name.removesuffix("/").split("/")
                mode = (entry.external_attr >> 16) & 0o170000
                if (entry.orig_filename != name or not name.startswith("libs/")
                        or "\\" in name or any(ord(char) < 32 or char in '<>:"|?*' for char in name)
                        or any(part in ("", ".", "..") or part.endswith((".", " ")) for part in parts)
                        or mode not in (0, 0o100000, 0o040000)):
                    raise ValueError(f"unsafe path in {platform} library archive")
                key = name.rstrip("/").casefold()
                if key in names:
                    raise ValueError(f"duplicate path in {platform} library archive")
                names[key] = entry.is_dir()
                if not entry.is_dir():
                    expanded += entry.file_size
                    if entry.filename.lower().endswith(".prx"):
                        runtimes.append(entry)
            for name in names:
                parts = name.split("/")
                if any(names.get("/".join(parts[:index])) is False for index in range(1, len(parts))):
                    raise ValueError(f"file is also a directory in {platform} library archive")
            if (expanded != asset["expandedBytes"] or expanded > MAX_ARCHIVE_BYTES
                    or not runtimes or any(runtime.file_size == 0 for runtime in runtimes)):
                raise ValueError(f"invalid expanded contents in {platform} library archive")
            corrupt = archive.testzip()
            if corrupt:
                raise ValueError(f"corrupt {platform} library archive entry: {corrupt}")
    except (OSError, zipfile.BadZipFile, NotImplementedError) as error:
        raise ValueError(f"invalid {platform} library archive: {error}") from error


def validate_converter_release(converter, relocated=False, allow_pages_root=False):
    files = tree_files(converter)
    for name in ("release.json", "web-release.json", ".nojekyll"):
        if name not in files:
            raise ValueError(f"converter is missing {name}")
    release = read_json(converter / "release.json", "converter release manifest")
    web_release = read_json(converter / "web-release.json", "web converter manifest")
    if (not isinstance(release, dict) or set(release) != {"tag", "url", "revision", "platforms"}
            or not isinstance(web_release, dict) or set(web_release) != {"tag", "revision"}):
        raise ValueError("converter release manifests have an unsupported format")
    tag = release.get("tag")
    revision = release.get("revision")
    if (not isinstance(tag, str) or not re.fullmatch(r"v[0-9A-Za-z][0-9A-Za-z._-]*", tag)
            or not isinstance(release.get("url"), str)
            or release["url"] != f"https://github.com/boykopovar/AnyPS5/releases/tag/{tag}"
            or not isinstance(revision, str) or not re.fullmatch(r"[0-9a-f]{40}", revision)
            or web_release.get("tag") != tag or web_release.get("revision") != revision):
        raise ValueError("converter release manifests do not identify the same source release")
    expected_web_files = release_web_files(revision)
    platforms = release.get("platforms")
    if not isinstance(platforms, dict) or set(platforms) != {"linux", "windows"}:
        raise ValueError("converter release manifest must contain matching Linux and Windows libraries")
    expected_files = {*expected_web_files, "release.json", "web-release.json", ".nojekyll"}
    for platform in ("linux", "windows"):
        asset = platforms[platform]
        if not isinstance(asset, dict):
            raise ValueError(f"invalid {platform} library metadata")
        digest = asset.get("sha256")
        if not isinstance(digest, str) or not re.fullmatch(r"[0-9a-f]{64}", digest):
            raise ValueError(f"invalid {platform} library hash")
        relative = f"libraries/{platform}-{digest}.zip"
        expected_files.add(relative)
        library_path = converter / relative
        if relative not in files or library_path.is_symlink():
            raise ValueError(f"converter is missing the matching {platform} library archive")
        validate_library_archive(library_path, platform, asset)
    pages_extras = set()
    if allow_pages_root:
        pages_extras = {*PROGRESS_FILES, *(f"input-mapper/{name}" for name in MAPPER_FILES)}
    actual_converter_files = files - pages_extras
    if actual_converter_files != expected_files:
        missing = sorted(expected_files - actual_converter_files)
        extra = sorted(actual_converter_files - expected_files)
        detail = ", ".join((([f"missing {', '.join(missing)}"] if missing else [])
                             + ([f"unexpected {', '.join(extra)}"] if extra else [])))
        raise ValueError(f"converter bundle does not match its release manifest: {detail}")
    index_path = converter / "index.html"
    html = index_path.read_text(encoding="utf-8")
    expected_links = (("../progress.html", "../history.html") if relocated
                      else ("progress.html", "history.html"))
    for href in expected_links:
        if f'href="{href}"' not in html:
            raise ValueError(f"converter route is missing its {href} link")
    if relocated and ('href="progress.html"' in html or 'href="history.html"' in html):
        raise ValueError("converter progress links were not relocated")
    return release


class LocalLinks(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.references = []
        self.ids = set()

    def handle_starttag(self, tag, attrs):
        attributes = dict(attrs)
        if "id" in attributes:
            self.ids.add(attributes["id"])
        for name in ("href", "src"):
            if name in attributes:
                self.references.append(attributes[name])


def validate_local_links(page, root, check_fragments=True):
    parser = LocalLinks()
    parser.feed(page.read_text(encoding="utf-8"))
    for reference in parser.references:
        parsed = urlsplit(reference)
        if parsed.scheme or parsed.netloc:
            continue
        if parsed.path:
            decoded = unquote(parsed.path)
            target = (root / decoded.lstrip("/")) if decoded.startswith("/") else (page.parent / decoded)
            target = target.resolve()
            if root.resolve() not in (target, *target.parents):
                raise ValueError(f"local link escapes Pages artifact: {reference}")
            if target.is_dir():
                target = target / "index.html"
            if not target.is_file():
                raise ValueError(f"broken Pages link in {page.relative_to(root)}: {reference}")
        elif check_fragments and parsed.fragment and parsed.fragment not in parser.ids:
            raise ValueError(f"broken Pages fragment in {page.relative_to(root)}: {reference}")


def validate_pages_artifact(root):
    root = Path(root)
    files = tree_files(root)
    required = {*PROGRESS_FILES, ".nojekyll", "index.html", "site.css", "converter/index.html",
                "converter/release.json", "converter/web-release.json"}
    required.update(f"input-mapper/{name}" for name in MAPPER_FILES)
    missing = sorted(required - files)
    if missing:
        raise ValueError(f"Pages artifact is missing required routes or assets: {', '.join(missing)}")
    if "converter/app.mjs" not in files or "converter/native/relinker_wasm.wasm" not in files:
        raise ValueError("Pages artifact is missing the converter application or WebAssembly binary")
    validate_converter_release(root / "converter", relocated=True)
    homepage = root / "index.html"
    html = homepage.read_text(encoding="utf-8")
    for reference in ("./converter/", "./progress.html", "./history.html"):
        if reference not in html:
            raise ValueError(f"RecompileX homepage is missing its {reference} route")
    if "https://icbto09.github.io/RecompileX/assets/social-preview.png" not in html:
        raise ValueError("RecompileX homepage social preview metadata is missing")
    if PAGES_LAYOUT_MARKER not in html:
        raise ValueError("RecompileX homepage layout marker is missing")
    validate_local_links(homepage, root)
    for route in ("converter/index.html", "progress.html", "history.html", "input-mapper/index.html"):
        validate_local_links(root / route, root, check_fragments=route != "input-mapper/index.html")
    return True


def patch_converter_links(index):
    html = index.read_text(encoding="utf-8")
    for original, replacement in (("progress.html", "../progress.html"),
                                  ("history.html", "../history.html")):
        old = f'href="{original}"'
        if html.count(old) != 1:
            raise ValueError(f"expected exactly one converter link to {original}")
        html = html.replace(old, f'href="{replacement}"', 1)
    index.write_text(html, encoding="utf-8")


def copy_checked_tree(source, destination):
    tree_files(source)
    shutil.copytree(source, destination, copy_function=shutil.copy2)


def copy_converter_bundle(source, destination, release):
    relative_files = set(release_web_files(release["revision"]))
    relative_files.update(("release.json", "web-release.json", ".nojekyll"))
    relative_files.update(asset["path"] for asset in release["platforms"].values())
    for relative in sorted(relative_files):
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source / relative, target)


def assemble_pages_artifact(artifact, website):
    artifact = Path(artifact).absolute()
    website = Path(website).absolute()
    if artifact.is_symlink() or not artifact.is_dir():
        raise ValueError(f"Pages artifact must be a regular directory: {artifact}")
    if website.is_symlink() or not website.is_dir():
        raise ValueError(f"website source must be a regular directory: {website}")
    if artifact == website or artifact in website.parents or website in artifact.parents:
        raise ValueError("Pages artifact and website source must be separate directories")
    tree_files(artifact)
    website_files = tree_files(website)
    if not {"index.html", "site.css", "assets/social-preview.png"}.issubset(website_files):
        raise ValueError("website source is missing its homepage, stylesheet or social preview")
    converter_release = validate_converter_release(artifact, allow_pages_root=True)
    for name in PROGRESS_FILES:
        path = artifact / name
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Pages artifact is missing generated route {name}")
    for name in MAPPER_FILES:
        path = artifact / "input-mapper" / name
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Pages artifact is missing input-mapper asset {name}")

    temporary = Path(tempfile.mkdtemp(prefix=".pages-assembly-", dir=artifact.parent))
    stage = temporary / "site"
    previous = temporary / "previous"
    replaced = False
    try:
        stage.mkdir()
        for name in PROGRESS_FILES:
            shutil.copy2(artifact / name, stage / name)
        shutil.copy2(artifact / ".nojekyll", stage / ".nojekyll")
        copy_checked_tree(artifact / "input-mapper", stage / "input-mapper")
        copy_converter_bundle(artifact, stage / "converter", converter_release)
        patch_converter_links(stage / "converter/index.html")
        for relative in sorted(website_files):
            target = stage / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(website / relative, target)
        validate_pages_artifact(stage)
        artifact.rename(previous)
        try:
            stage.rename(artifact)
            replaced = True
        except (OSError, KeyboardInterrupt):
            previous.rename(artifact)
            raise
    finally:
        if replaced or (previous.exists() and artifact.exists()):
            shutil.rmtree(temporary)
        elif previous.exists() and not artifact.exists():
            previous.rename(artifact)
            shutil.rmtree(temporary)
        elif not previous.exists():
            shutil.rmtree(temporary)
    print(f"Assembled RecompileX Pages site at {artifact}")
    return artifact


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--artifact", type=Path, required=True,
                        help="Pages build directory after converter, progress and input-mapper assembly")
    parser.add_argument("--website", type=Path, default=Path("website"),
                        help="RecompileX static homepage source directory")
    args = parser.parse_args(argv)
    try:
        assemble_pages_artifact(args.artifact, args.website)
        return 0
    except (OSError, ValueError, zipfile.BadZipFile) as error:
        parser.error(str(error))


if __name__ == "__main__":
    sys.exit(main())
