import hashlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from urllib.error import HTTPError, URLError
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import build_web
import pages_site_mode
import prepare_pages


class FakeResponse:
    status = 200

    def __init__(self, body):
        self.body = body

    def __enter__(self):
        return self

    def __exit__(self, *args):
        return None

    def read(self, size=-1):
        return self.body[:size]


def library_archive(platform):
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("libs/libc.prx", f"{platform} library fixture".encode())
    return buffer.getvalue()


def tree_snapshot(root):
    return {path.relative_to(root).as_posix(): path.read_bytes()
            for path in root.rglob("*") if path.is_file()}


class PagesArtifactTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.artifact = self.root / "web"
        self.artifact.mkdir()
        self.create_artifact()
        self.website = ROOT / "website"

    def create_artifact(self):
        revision = build_web.subprocess.run(
            ["git", "-C", str(ROOT), "rev-parse", "HEAD"],
            check=True,
            capture_output=True,
            text=True,
        ).stdout.strip()
        converter = self.artifact
        for name in build_web.release_web_files(revision):
            target = converter / name
            target.parent.mkdir(parents=True, exist_ok=True)
            source = ROOT / "demo/web" / name
            if name == "LICENSE":
                source = ROOT / name
            target.write_bytes(source.read_bytes() if source.is_file() else b"synthetic wasm payload")
        (converter / "index.html").write_text(
            (ROOT / "demo/web/index.html").read_text(encoding="utf-8"), encoding="utf-8")
        (converter / "web-release.json").write_text(
            json.dumps({"tag": "v1.2.3", "revision": revision}) + "\n", encoding="utf-8")
        libraries = converter / "libraries"
        libraries.mkdir()
        platform_records = {}
        self.library_contents = {}
        for platform in ("linux", "windows"):
            contents = library_archive(platform)
            self.library_contents[platform] = contents
            digest = hashlib.sha256(contents).hexdigest()
            path = f"libraries/{platform}-{digest}.zip"
            (converter / path).write_bytes(contents)
            platform_records[platform] = {
                "path": path,
                "size": len(contents),
                "expandedBytes": len(f"{platform} library fixture".encode()),
                "sha256": digest,
            }
        (converter / "release.json").write_text(json.dumps({
            "tag": "v1.2.3",
            "url": "https://github.com/boykopovar/AnyPS5/releases/tag/v1.2.3",
            "revision": revision,
            "platforms": platform_records,
        }, indent=2) + "\n", encoding="utf-8")
        (converter / ".nojekyll").touch()
        for name in prepare_pages.PROGRESS_FILES:
            (converter / name).write_text(f"fixture {name}\n", encoding="utf-8")
        mapper = converter / "input-mapper"
        mapper.mkdir()
        for name in prepare_pages.MAPPER_FILES:
            (mapper / name).write_text(f"fixture mapper {name}\n", encoding="utf-8")

    def test_assembles_home_converter_progress_history_and_mapper(self):
        before = tree_snapshot(self.artifact)
        release_before = json.loads((self.artifact / "release.json").read_text(encoding="utf-8"))
        self.assertEqual(prepare_pages.assemble_pages_artifact(self.artifact, self.website), self.artifact)
        self.assertTrue(prepare_pages.validate_pages_artifact(self.artifact))
        for relative, contents in before.items():
            if relative in prepare_pages.PROGRESS_FILES or relative == ".nojekyll" or relative.startswith("input-mapper/"):
                self.assertEqual((self.artifact / relative).read_bytes(), contents, relative)
                continue
            if relative == "index.html":
                contents = contents.replace(b'href="progress.html"', b'href="../progress.html"')
                contents = contents.replace(b'href="history.html"', b'href="../history.html"')
                target = "converter/index.html"
            else:
                target = f"converter/{relative}"
            self.assertEqual((self.artifact / target).read_bytes(), contents, target)
        for name in prepare_pages.PROGRESS_FILES:
            self.assertEqual((self.artifact / name).read_bytes(), before[name])
        for name in prepare_pages.MAPPER_FILES:
            self.assertEqual((self.artifact / "input-mapper" / name).read_bytes(),
                             before[f"input-mapper/{name}"])
        self.assertEqual(json.loads((self.artifact / "converter/release.json").read_text(encoding="utf-8")),
                         release_before)
        self.assertEqual((self.artifact / "index.html").read_bytes(), (self.website / "index.html").read_bytes())
        self.assertFalse((self.artifact / "app.mjs").exists())
        homepage = (self.artifact / "index.html").read_text(encoding="utf-8")
        self.assertIn('href="./converter/"', homepage)
        self.assertIn("AnyPS5 implementation progress", homepage)
        self.assertIn("not RecompileX iOS compatibility", homepage)
        for platform, contents in self.library_contents.items():
            asset = release_before["platforms"][platform]
            self.assertEqual((self.artifact / "converter" / asset["path"]).read_bytes(), contents)

    def test_invalid_library_hash_fails_without_changing_existing_artifact(self):
        manifest_path = self.artifact / "release.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["platforms"]["linux"]["sha256"] = "0" * 64
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        before = tree_snapshot(self.artifact)
        with self.assertRaisesRegex(ValueError, "matching linux library|library path|library hash"):
            prepare_pages.assemble_pages_artifact(self.artifact, self.website)
        self.assertEqual(tree_snapshot(self.artifact), before)

    def test_release_source_revision_must_match_both_manifests(self):
        path = self.artifact / "web-release.json"
        metadata = json.loads(path.read_text(encoding="utf-8"))
        metadata["revision"] = "0" * 40
        path.write_text(json.dumps(metadata), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "same source release"):
            prepare_pages.validate_converter_release(self.artifact)


class DeployedLayoutTests(unittest.TestCase):
    def test_explicit_opt_in_does_not_need_a_live_site_request(self):
        def fail(*args, **kwargs):
            raise AssertionError("explicit opt-in must not make a network request")

        self.assertTrue(pages_site_mode.deployed_site_has_recompilex_layout(
            "https://icbto09.github.io/RecompileX/", requested=True, opener=fail))

    def test_marker_preserves_the_integrated_layout_on_future_workflow_triggers(self):
        body = (prepare_pages.PAGES_LAYOUT_MARKER + " existing homepage").encode()
        self.assertTrue(pages_site_mode.deployed_site_has_recompilex_layout(
            "https://icbto09.github.io/RecompileX/", opener=lambda *args, **kwargs: FakeResponse(body)))

    def test_existing_upstream_layout_remains_on_the_legacy_artifact(self):
        self.assertFalse(pages_site_mode.deployed_site_has_recompilex_layout(
            "https://icbto09.github.io/RecompileX/", opener=lambda *args, **kwargs: FakeResponse(b"AnyPS5")))

    def test_not_found_means_first_deployment_and_other_network_failures_fail_closed(self):
        def missing(*args, **kwargs):
            raise HTTPError("https://example.test/", 404, "missing", {}, None)

        self.assertFalse(pages_site_mode.deployed_site_has_recompilex_layout(
            "https://icbto09.github.io/RecompileX/", opener=missing))
        with self.assertRaisesRegex(ValueError, "currently deployed"):
            pages_site_mode.deployed_site_has_recompilex_layout(
                "https://icbto09.github.io/RecompileX/",
                opener=lambda *args, **kwargs: (_ for _ in ()).throw(URLError("offline")))


if __name__ == "__main__":
    unittest.main()
