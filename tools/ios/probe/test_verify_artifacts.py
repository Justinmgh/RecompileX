import json
import plistlib
import subprocess
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

import verify_artifacts


SOURCE_REVISION = "0123456789abcdef0123456789abcdef01234567"
DEPENDENCIES = (
    "/System/Library/Frameworks/UIKit.framework/UIKit",
    "/System/Library/Frameworks/Foundation.framework/Foundation",
    "/System/Library/Frameworks/UniformTypeIdentifiers.framework/UniformTypeIdentifiers",
    "/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics",
    "/usr/lib/libz.1.dylib",
    "/usr/lib/libobjc.A.dylib",
)


def make_macho(file_type, commands):
    encoded = b"".join(commands)
    header = struct.pack("<IiiIIIII", 0xFEEDFACF, 0x0100000C, 0, file_type,
                         len(commands), len(encoded), 0, 0)
    return header + encoded


def command(command_type, body):
    size = 8 + len(body)
    size = (size + 7) & ~7
    return struct.pack("<II", command_type, size) + body + bytes(size - 8 - len(body))


def build_version():
    return command(0x32, struct.pack("<IIII", 2, 18 << 16, (26 << 16) | (5 << 8), 0))


def rpath(path):
    raw = path.encode() + b"\0"
    return command(0x8000001C, struct.pack("<I", 12) + raw)


def dylib_command(command_type, path):
    raw = path.encode() + b"\0"
    return command(command_type, struct.pack("<IIII", 24, 0, 0, 0) + raw)


def make_fixture(root):
    app = root / "RxProbe.app"
    framework = app / "Frameworks/RxReference.framework"
    framework.mkdir(parents=True, exist_ok=True)
    info = {
        "CFBundleIdentifier": "com.recompilex.RxProbe",
        "CFBundleExecutable": "RxProbe",
        "CFBundlePackageType": "APPL",
        "CFBundleSupportedPlatforms": ["iPhoneOS"],
        "MinimumOSVersion": "18.0",
        "UIApplicationSceneManifest": {},
    }
    (app / "Info.plist").write_bytes(plistlib.dumps(info))
    reference_info = {
        "CFBundleIdentifier": "com.recompilex.RxProbe.RxReference",
        "CFBundleExecutable": "RxReference",
        "CFBundlePackageType": "FMWK",
    }
    (framework / "Info.plist").write_bytes(plistlib.dumps(reference_info))
    main_commands = [build_version(), rpath("@executable_path/Frameworks")]
    main_commands.extend(dylib_command(0x0C, path) for path in DEPENDENCIES)
    main = make_macho(2, main_commands)
    reference = make_macho(6, [dylib_command(0x0D, "@rpath/RxReference.framework/RxReference"), build_version()])
    executable = app / "RxProbe"
    executable.write_bytes(main)
    executable.chmod(0o755)
    reference_executable = framework / "RxReference"
    reference_executable.write_bytes(reference)
    reference_executable.chmod(0o755)
    ipa = root / "RxProbe-unsigned.ipa"
    with zipfile.ZipFile(ipa, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("Payload/", b"")
        for path in sorted(app.rglob("*")):
            relative = path.relative_to(root).as_posix()
            if path.is_dir():
                archive.writestr("Payload/" + relative + "/", b"")
            else:
                member = "Payload/" + relative
                item = zipfile.ZipInfo(member)
                executable_mode = path in (executable, reference_executable)
                item.external_attr = ((0o100755 if executable_mode else 0o100644) << 16)
                archive.writestr(item, path.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
    wrapper = root / "RxProbe-unsigned.zip"
    with zipfile.ZipFile(wrapper, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.write(ipa, ipa.name)
    return app, ipa, wrapper


class RxProbeArtifactVerificationTests(unittest.TestCase):
    def test_valid_artifact_records_binary_hashes_and_runtime_dependencies(self):
        with tempfile.TemporaryDirectory() as directory:
            app, ipa, wrapper = make_fixture(Path(directory))
            manifest = verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")
            self.assertEqual(manifest["sourceRevision"], SOURCE_REVISION)
            self.assertEqual(manifest["bundle"]["main"]["architecture"], "arm64")
            self.assertIn("@executable_path/Frameworks", manifest["bundle"]["main"]["runpaths"])
            self.assertEqual(manifest["bundle"]["reference"]["installName"], "@rpath/RxReference.framework/RxReference")
            self.assertEqual(manifest["bundle"]["files"]["RxProbe"]["sha256"], verify_artifacts.digest((app / "RxProbe").read_bytes()))
            output = Path(directory) / "manifest.json"
            subprocess.run((sys.executable, str(Path(verify_artifacts.__file__).resolve()),
                            "--app", str(app), "--ipa", str(ipa), "--zip", str(wrapper),
                            "--source-revision", SOURCE_REVISION, "--xcode-version", "26.6",
                            "--xcode-build", "17F113", "--sdk-version", "26.5", "--output", str(output)),
                           check=True, capture_output=True)
            written = json.loads(output.read_text())
            self.assertEqual(written["ipa"]["sha256"], manifest["ipa"]["sha256"])
            self.assertEqual(written["toolchain"]["xcodeBuild"], "17F113")

    def test_rejects_tampered_ipa_and_unsigned_signature_files(self):
        with tempfile.TemporaryDirectory() as directory:
            app, ipa, wrapper = make_fixture(Path(directory))
            with zipfile.ZipFile(ipa) as archive:
                entries = [(item.filename, archive.read(item)) for item in archive.infolist()]
            with zipfile.ZipFile(ipa, "w", zipfile.ZIP_DEFLATED) as archive:
                for name, data in entries:
                    archive.writestr(name, data + b"tampered" if name.endswith("/RxProbe") else data,
                                      compress_type=zipfile.ZIP_DEFLATED)
            with self.assertRaisesRegex(ValueError, "differs from the validated app bundle"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")
            with zipfile.ZipFile(ipa, "w", zipfile.ZIP_DEFLATED) as archive:
                for name, data in entries:
                    archive.writestr(name, data, compress_type=zipfile.ZIP_DEFLATED)
                archive.writestr("Payload/RxProbe.app/_CodeSignature/CodeResources", b"signature")
            with self.assertRaisesRegex(ValueError, "file list differs"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")

    def test_rejects_bad_provenance_sdk_and_runtime_path(self):
        with tempfile.TemporaryDirectory() as directory:
            app, ipa, wrapper = make_fixture(Path(directory))
            with self.assertRaisesRegex(ValueError, "source revision"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, "main", "26.6", "17F113", "26.5")
            with self.assertRaisesRegex(ValueError, "SDK"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "27.0")
            (app / "RxProbe").write_bytes(make_macho(2, [build_version(), *[dylib_command(0x0C, path) for path in DEPENDENCIES]]))
            with self.assertRaisesRegex(ValueError, "embedded Frameworks"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")
            missing_graphics = make_macho(2, [build_version(), rpath("@executable_path/Frameworks"),
                                              *[dylib_command(0x0C, path) for path in DEPENDENCIES if "CoreGraphics" not in path]])
            (app / "RxProbe").write_bytes(missing_graphics)
            with self.assertRaisesRegex(ValueError, "CoreGraphics.framework/CoreGraphics"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")

    def test_rejects_signed_macho_and_wrong_architecture(self):
        with tempfile.TemporaryDirectory() as directory:
            app, ipa, wrapper = make_fixture(Path(directory))
            signed_main = make_macho(2, [build_version(), rpath("@executable_path/Frameworks"),
                                         *[dylib_command(0x0C, path) for path in DEPENDENCIES],
                                         command(0x1D, struct.pack("<II", 0, 0))])
            (app / "RxProbe").write_bytes(signed_main)
            with self.assertRaisesRegex(ValueError, "must not contain Mach-O code signatures"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")
            x86_header = struct.pack("<IiiIIIII", 0xFEEDFACF, 0x01000007, 3, 2, 0, 0, 0, 0)
            (app / "RxProbe").write_bytes(x86_header)
            with self.assertRaisesRegex(ValueError, "not an ARM64 Mach-O"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")

    def test_rejects_unsafe_archive_and_nonmatching_wrapper(self):
        with tempfile.TemporaryDirectory() as directory:
            app, ipa, wrapper = make_fixture(Path(directory))
            with zipfile.ZipFile(ipa, "w") as archive:
                archive.writestr("../escape", b"bad")
            with self.assertRaisesRegex(ValueError, "unsafe or duplicate ZIP member"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")
            app, ipa, wrapper = make_fixture(Path(directory))
            with zipfile.ZipFile(wrapper, "w") as archive:
                archive.writestr(ipa.name, b"different")
            with self.assertRaisesRegex(ValueError, "byte-for-byte"):
                verify_artifacts.verify_artifacts(app, ipa, wrapper, SOURCE_REVISION, "26.6", "17F113", "26.5")


if __name__ == "__main__":
    unittest.main()
