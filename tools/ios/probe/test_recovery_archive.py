import io
import json
import os
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path

import app_provenance
import recovery_archive
from test_verify_artifacts import SOURCE_REVISION, make_fixture


ROOT = Path(__file__).resolve().parents[3]


def create_ditto_stub(directory):
    tools = directory / "host-tools"
    tools.mkdir()
    ditto = tools / "ditto"
    ditto.write_text("#!/bin/sh\ncp -Rp \"$1\" \"$2\"\n")
    ditto.chmod(0o755)
    return tools


class RxProbeRecoveryArchiveTests(unittest.TestCase):
    def create_fixture(self, root):
        app, _, _ = make_fixture(root)
        metadata = root / "build/rxprobe-app-provenance.json"
        app_provenance.record_app_provenance(app, SOURCE_REVISION, "26.6", "17F113", "26.5", metadata)
        archive = root / "build/RxProbe-compiled-recovery.tar.gz"
        created = subprocess.run((sys.executable, str(Path(recovery_archive.__file__).resolve()),
                                  "--create", "--app", str(app), "--metadata", str(metadata),
                                  "--archive", str(archive)), text=True, capture_output=True)
        if created.returncode != 0:
            raise AssertionError(created.stderr + created.stdout)
        return app, metadata, archive

    def test_archive_round_trip_preserves_source_provenance_and_executable_modes(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            app, _, archive = self.create_fixture(root)
            recovered = root / "recovered"
            extracted = subprocess.run((sys.executable, str(Path(recovery_archive.__file__).resolve()),
                                        "--extract", "--archive", str(archive),
                                        "--destination", str(recovered)), text=True, capture_output=True)
            self.assertEqual(extracted.returncode, 0, extracted.stdout + extracted.stderr)
            metadata = app_provenance.verify_app_provenance(
                recovered / "RxProbe.app", recovered / "rxprobe-app-provenance.json")
            self.assertEqual(metadata["sourceRevision"], SOURCE_REVISION)
            self.assertEqual((app / "RxProbe").stat().st_mode & 0o777, (recovered / "RxProbe.app/RxProbe").stat().st_mode & 0o777)
            self.assertEqual((app / "RxProbe").stat().st_mode & 0o111, 0o111)
            self.assertEqual((app / "Info.plist").stat().st_mode & 0o777, (recovered / "RxProbe.app/Info.plist").stat().st_mode & 0o777)
            verified = subprocess.run((sys.executable, str(Path(recovery_archive.__file__).resolve()),
                                      "--verify", "--archive", str(archive)), text=True, capture_output=True)
            self.assertEqual(verified.returncode, 0, verified.stdout + verified.stderr)
            with self.assertRaisesRegex(ValueError, "already exists"):
                recovery_archive.extract_recovery_archive(archive, recovered)

    def test_extracted_recovery_can_be_packaged_without_recompiling(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            _, _, archive = self.create_fixture(root)
            recovered = root / "recovered"
            recovery_archive.extract_recovery_archive(archive, recovered)
            build_dir = root / "package-work"
            output = root / "deliverables/RxProbe-recovered.ipa"
            tools = create_ditto_stub(root)
            environment = os.environ.copy()
            environment["PATH"] = str(tools) + os.pathsep + environment["PATH"]
            result = subprocess.run((
                "bash", str(ROOT / "tools/ios/package-rx-probe-app.sh"),
                str(recovered / "RxProbe.app"), str(output),
                str(recovered / "rxprobe-app-provenance.json"), str(build_dir),
            ), text=True, capture_output=True, env=environment)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            manifest = json.loads(output.with_name("RxProbe-recovered-manifest.json").read_text())
            self.assertEqual(manifest["sourceRevision"], SOURCE_REVISION)
            self.assertTrue(output.is_file())
            self.assertTrue(output.with_suffix(".zip").is_file())

    def test_rejects_tampering_and_unsafe_archive_entries_without_partial_output(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            app, metadata, archive = self.create_fixture(root)
            tampered = root / "tampered.tar.gz"
            with tarfile.open(archive, "r:gz") as source, tarfile.open(tampered, "w:gz") as target:
                for member in source.getmembers():
                    payload = source.extractfile(member).read() if member.isfile() else None
                    if member.name == "RxProbe.app/RxProbe":
                        payload = bytes((payload[0] ^ 1,)) + payload[1:]
                    target.addfile(member, io.BytesIO(payload) if payload is not None else None)
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                recovery_archive.verify_recovery_archive(tampered)
            malicious = root / "malicious.tar.gz"
            with tarfile.open(malicious, "w:gz") as target:
                item = tarfile.TarInfo("../outside")
                item.size = 1
                target.addfile(item, io.BytesIO(b"x"))
            destination = root / "not-created"
            with self.assertRaisesRegex(ValueError, "unsafe or duplicate path"):
                recovery_archive.extract_recovery_archive(malicious, destination)
            self.assertFalse(destination.exists())
            self.assertFalse(list(root.glob("not-created.*")))
            self.assertFalse((root / "outside").exists())
            self.assertTrue(app.is_dir())
            self.assertTrue(metadata.is_file())

    def test_failed_archive_creation_does_not_publish_partial_output(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            app, metadata, _ = self.create_fixture(root)
            executable = app / "RxProbe"
            content = executable.read_bytes()
            executable.write_bytes(bytes((content[0] ^ 1,)) + content[1:])
            output = root / "build/failed-recovery.tar.gz"
            with self.assertRaisesRegex(ValueError, "hashes or paths differ"):
                recovery_archive.create_recovery_archive(app, metadata, output)
            self.assertFalse(output.exists())
            self.assertFalse(list(output.parent.glob(output.name + ".*.tmp")))


if __name__ == "__main__":
    unittest.main()
