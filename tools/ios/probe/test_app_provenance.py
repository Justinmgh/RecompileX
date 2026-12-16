import json
import stat
import tempfile
import unittest
from pathlib import Path

import app_provenance
from test_verify_artifacts import SOURCE_REVISION, make_fixture


class RxProbeAppProvenanceTests(unittest.TestCase):
    def test_records_and_verifies_exact_compiled_app_inventory(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            app, _, _ = make_fixture(root)
            metadata_path = root / "build/rxprobe-app-provenance.json"
            metadata = app_provenance.record_app_provenance(
                app, SOURCE_REVISION, "26.6", "17F113", "26.5", metadata_path)
            verified = app_provenance.verify_app_provenance(app, metadata_path)
            self.assertEqual(verified["status"], "compiled-app")
            self.assertEqual(metadata["appFiles"]["RxProbe"]["bytes"], (app / "RxProbe").stat().st_size)
            self.assertEqual(len(verified["appFiles"]), len(list(path for path in app.rglob("*") if path.is_file())))

    def test_rejects_changed_missing_and_added_app_files(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            app, _, _ = make_fixture(root)
            metadata_path = root / "build/rxprobe-app-provenance.json"
            app_provenance.record_app_provenance(app, SOURCE_REVISION, "26.6", "17F113", "26.5", metadata_path)
            executable = app / "RxProbe"
            original = executable.read_bytes()
            original_mode = stat.S_IMODE(executable.stat().st_mode)
            executable.write_bytes(original + b"changed")
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                app_provenance.verify_app_provenance(app, metadata_path)
            executable.write_bytes(original)
            executable.chmod(original_mode & ~0o111)
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                app_provenance.verify_app_provenance(app, metadata_path)
            executable.chmod(original_mode)
            empty_directory = app / "unexpected-empty"
            empty_directory.mkdir()
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                app_provenance.verify_app_provenance(app, metadata_path)
            empty_directory.rmdir()
            (app / "unexpected.bin").write_bytes(b"extra")
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                app_provenance.verify_app_provenance(app, metadata_path)
            (app / "unexpected.bin").unlink()
            (app / "RxProbe").unlink()
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                app_provenance.verify_app_provenance(app, metadata_path)

    def test_rejects_malformed_or_incompatible_provenance(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            app, _, _ = make_fixture(root)
            metadata_path = root / "build/rxprobe-app-provenance.json"
            with self.assertRaisesRegex(ValueError, "full lowercase Git commit SHA"):
                app_provenance.record_app_provenance(app, "main", "26.6", "17F113", "26.5", metadata_path)
            app_provenance.record_app_provenance(app, SOURCE_REVISION, "26.6", "17F113", "26.5", metadata_path)
            metadata = json.loads(metadata_path.read_text())
            metadata["toolchain"]["targetArchitecture"] = "x86_64"
            metadata_path.write_text(json.dumps(metadata))
            with self.assertRaisesRegex(ValueError, "incompatible architecture"):
                app_provenance.verify_app_provenance(app, metadata_path)


if __name__ == "__main__":
    unittest.main()
