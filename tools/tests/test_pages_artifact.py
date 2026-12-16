import hashlib
import io
import json
from pathlib import Path
import re
import sys
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import build_web
import prepare_pages

RECOMPILEX_REPOSITORY = "icbto09/RecompileX"
RECOMPILEX_MANUAL_GATE = (
    "(github.repository == 'icbto09/RecompileX' && github.event_name == 'workflow_dispatch' "
    "&& github.event.inputs.deploy_recompilex_website == 'true')"
)
UPSTREAM_GATE = (
    "(github.repository != 'icbto09/RecompileX' && !github.event.repository.fork "
    "&& (github.event_name != 'workflow_run' || github.event.workflow_run.conclusion == 'success'))"
)
PROGRESS_GATE = "github.repository != 'icbto09/RecompileX' && !github.event.repository.fork"


def workflow_job_condition(workflow, job):
    match = re.search(rf"(?m)^  {re.escape(job)}:\n    if: \$\{{\{{ (.+) \}}\}}$", workflow)
    if not match:
        raise AssertionError(f"missing explicit condition for {job} job")
    return match.group(1)


def pages_job_allowed(repository, is_fork, event, website_checkbox, workflow_run_conclusion="success"):
    if repository == RECOMPILEX_REPOSITORY:
        return event == "workflow_dispatch" and website_checkbox is True
    return not is_fork and (event != "workflow_run" or workflow_run_conclusion == "success")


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


class PagesWorkflowPolicyTests(unittest.TestCase):
    def setUp(self):
        self.pages_workflow = (ROOT / ".github/workflows/pages.yml").read_text(encoding="utf-8")
        self.progress_workflow = (ROOT / ".github/workflows/pages-progress.yml").read_text(encoding="utf-8")

    def test_explicitly_authorized_recompilex_manual_deployment_is_allowed(self):
        expected = f"{RECOMPILEX_MANUAL_GATE} || {UPSTREAM_GATE}"
        self.assertEqual(workflow_job_condition(self.pages_workflow, "pages"), expected)
        self.assertTrue(pages_job_allowed(RECOMPILEX_REPOSITORY, True, "workflow_dispatch", True))
        self.assertRegex(
            self.pages_workflow,
            r"(?m)^      deploy_recompilex_website:\n        description: Include the RecompileX homepage and keep the converter under /converter/\n        required: true\n        type: boolean\n        default: false$",
        )
        self.assertIn(
            f"if: ${{{{ github.repository == '{RECOMPILEX_REPOSITORY}' && github.event_name == 'workflow_dispatch' "
            "&& github.event.inputs.deploy_recompilex_website == 'true' }}",
            self.pages_workflow,
        )
        self.assertIn("needs: pages", self.pages_workflow)

    def test_recompilex_manual_deployment_without_checkbox_is_rejected(self):
        self.assertFalse(pages_job_allowed(RECOMPILEX_REPOSITORY, True, "workflow_dispatch", False))

    def test_all_automatic_recompilex_triggers_are_rejected(self):
        for event in ("push", "schedule", "release", "workflow_run"):
            with self.subTest(event=event):
                self.assertFalse(pages_job_allowed(RECOMPILEX_REPOSITORY, True, event, True))

    def test_unrelated_forks_remain_rejected(self):
        self.assertEqual(workflow_job_condition(self.pages_workflow, "pages"),
                         f"{RECOMPILEX_MANUAL_GATE} || {UPSTREAM_GATE}")
        self.assertFalse(pages_job_allowed("someone/another-fork", True, "workflow_dispatch", True))

    def test_nonfork_upstream_pages_triggers_keep_their_existing_policy(self):
        self.assertTrue(pages_job_allowed("boykopovar/AnyPS5", False, "schedule", False))
        self.assertTrue(pages_job_allowed("boykopovar/AnyPS5", False, "workflow_run", False, "success"))
        self.assertFalse(pages_job_allowed("boykopovar/AnyPS5", False, "workflow_run", False, "failure"))

    def test_pages_progress_never_dispatches_automatically_for_recompilex(self):
        self.assertEqual(workflow_job_condition(self.progress_workflow, "progress"), PROGRESS_GATE)
        self.assertIn("gh workflow run pages.yml --ref main", self.progress_workflow)

    def test_workflows_no_longer_depend_on_the_live_layout_marker(self):
        self.assertNotIn("pages_site_mode.py", self.pages_workflow)
        self.assertNotIn("pages_layout_existing", self.pages_workflow)
        self.assertNotIn("recompilex-pages-layout", self.pages_workflow + self.progress_workflow)


if __name__ == "__main__":
    unittest.main()
