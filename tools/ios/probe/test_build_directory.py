import subprocess
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
HELPER = ROOT / "tools/ios/probe/build-directory.sh"


class RxProbeBuildDirectoryTests(unittest.TestCase):
    def test_build_script_creates_directory_before_configure_log_and_tee(self):
        script = (ROOT / "tools/ios/build-rx-probe.sh").read_text()
        prepare = script.index('prepare_rxprobe_build_directory "$build_dir"')
        log_path = script.index('configure_log="$build_dir/rxprobe-cmake-configure.log"')
        configure = script.index('2>&1 | tee "$configure_log"')
        self.assertLess(prepare, log_path)
        self.assertLess(prepare, configure)

    def test_creates_a_missing_nested_build_directory_before_logging(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "fresh" / "provider" / "build-rx-probe"
            result = subprocess.run(
                ("bash", "-c", 'source "$1"; prepare_rxprobe_build_directory "$2"; : > "$2/configure.log"',
                 "rxprobe-build-directory-test", str(HELPER), str(target)),
                text=True, capture_output=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertTrue((target / "configure.log").is_file())

    def test_rejects_a_symlink_build_directory(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            actual = root / "actual"
            actual.mkdir()
            link = root / "linked"
            link.symlink_to(actual, target_is_directory=True)
            result = subprocess.run(("bash", "-c", 'source "$1"; prepare_rxprobe_build_directory "$2"',
                                     "rxprobe-build-directory-test", str(HELPER), str(link)),
                                    text=True, capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("not a regular directory", result.stderr)


if __name__ == "__main__":
    unittest.main()
