import shutil
import tempfile
import unittest
from pathlib import Path

import preflight


ROOT = Path(__file__).resolve().parents[3]


class RxProbePreflightTests(unittest.TestCase):
    def test_current_source_and_link_configuration_pass(self):
        self.assertEqual(preflight.audit_project(ROOT), [])

    def test_missing_coregraphics_link_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for relative in (
                "tools/ios/probe/CMakeLists.txt",
                "tools/ios/probe/Main.mm",
                "tools/ios/probe/Probe.cpp",
                "tools/ios/probe/IpaArchive.cpp",
                "tools/ios/build-rx-probe.sh",
                "tools/ios/package-unsigned-ipa.sh",
                "tools/ios/probe/test-host.sh",
                "tools/ios/probe/verify_artifacts.py",
                ".github/workflows/rx-probe.yml",
                "codemagic.yaml",
            ):
                destination = root / relative
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(ROOT / relative, destination)
            cmake = root / "tools/ios/probe/CMakeLists.txt"
            cmake.write_text(cmake.read_text().replace('"-framework CoreGraphics"', '"-framework MissingGraphics"'))
            errors = preflight.audit_project(root)
            self.assertTrue(any("does not link -framework CoreGraphics" in error for error in errors))

    def test_duplicate_objc_runtime_setting_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for relative in (
                "tools/ios/probe/CMakeLists.txt",
                "tools/ios/probe/Main.mm",
                "tools/ios/probe/Probe.cpp",
                "tools/ios/probe/IpaArchive.cpp",
                "tools/ios/build-rx-probe.sh",
                "tools/ios/package-unsigned-ipa.sh",
                "tools/ios/probe/test-host.sh",
                "tools/ios/probe/verify_artifacts.py",
                ".github/workflows/rx-probe.yml",
                "codemagic.yaml",
            ):
                destination = root / relative
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(ROOT / relative, destination)
            cmake = root / "tools/ios/probe/CMakeLists.txt"
            cmake.write_text(cmake.read_text().replace("        XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME NO\n", ""))
            errors = preflight.audit_project(root)
            self.assertTrue(any("duplicate Objective-C runtime" in error for error in errors))

    def test_generated_xcode_configuration_checks_target_and_frameworks(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            (build / "CMakeCache.txt").write_text(
                "CMAKE_GENERATOR:INTERNAL=Xcode\n"
                "CMAKE_SYSTEM_NAME:STRING=iOS\n"
                "CMAKE_OSX_ARCHITECTURES:STRING=arm64\n"
                "CMAKE_OSX_DEPLOYMENT_TARGET:STRING=18.0\n"
                "CMAKE_OSX_SYSROOT:PATH=/Xcode/iPhoneOS26.5.sdk\n"
            )
            project = build / "RxProbe.xcodeproj"
            project.mkdir()
            (project / "project.pbxproj").write_text(
                "SDKROOT = iphoneos; ARCHS = arm64; IPHONEOS_DEPLOYMENT_TARGET = 18.0; "
                "CLANG_LINK_OBJC_RUNTIME = NO; @executable_path/Frameworks UIKit Foundation UniformTypeIdentifiers CoreGraphics RxReference"
            )
            self.assertEqual(preflight.audit_build_directory(build), [])
            cache = build / "CMakeCache.txt"
            cache.write_text(cache.read_text().replace("arm64", "x86_64"))
            self.assertTrue(any("CMAKE_OSX_ARCHITECTURES" in error for error in preflight.audit_build_directory(build)))
            cache.write_text(cache.read_text().replace("x86_64", "arm64"))
            project_path = project / "project.pbxproj"
            project_path.write_text(project_path.read_text().replace("@executable_path/Frameworks", "@loader_path/Frameworks"))
            self.assertTrue(any("embedded frameworks" in error for error in preflight.audit_build_directory(build)))

    def test_previous_actual_compiler_linker_and_objc_warnings_are_detected(self):
        previous_failure = "\n".join((
            "Main.mm:170: error: property ‘data’ not found on object of type ‘UTType’",
            "Main.mm:342: error: use of undeclared identifier ‘sender’",
            "Undefined symbols for architecture arm64:",
            '  "_CGRectGetMidX", referenced from:',
            '  "_CGRectGetMidY", referenced from:',
            "warning: ignoring duplicate libraries: '-lobjc'",
            "** BUILD FAILED **",
        ))
        findings = preflight.audit_build_log(previous_failure)
        self.assertEqual(len(findings), 6)
        self.assertTrue(any("UTType.data" in finding for finding in findings))
        self.assertTrue(any("sender" in finding for finding in findings))
        self.assertTrue(any("CGRectGetMidX" in finding for finding in findings))
        self.assertTrue(any("CGRectGetMidY" in finding for finding in findings))
        self.assertTrue(any("duplicate Objective-C runtime" in finding for finding in findings))
        self.assertEqual(preflight.audit_build_log("** BUILD SUCCEEDED **"), [])


if __name__ == "__main__":
    unittest.main()
