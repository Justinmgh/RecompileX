import os
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPOSITORY = Path(__file__).resolve().parents[3]
RUN = subprocess.run
PYTHON_INTERNALS = {
    "test_alignment_padding_limit_is_cumulative": "patches MAX_ALIGNMENT_PADDING",
    "test_contained_alignment_obeys_the_padding_limit": "patches MAX_ALIGNMENT_PADDING and bytearray",
    "test_empty_load_padding_limit_counts_only_added_bytes": "patches MAX_ALIGNMENT_PADDING",
    "test_write_failure_preserves_output_and_removes_temporary_files": "patches io.open",
    "test_close_failure_preserves_existing_output": "patches io.open",
    "test_temporary_file_creation_failure_preserves_existing_output": "patches io.open",
    "test_replace_failure_preserves_output_and_removes_temporary_files": "patches Path.replace",
    "test_temporary_name_collision_preserves_all_existing_files": "patches secrets.token_hex",
    "test_main_reconfigures_streams": "patches the Python stream objects",
}


def install(host):
    sys.path.insert(0, str(REPOSITORY / "tools"))
    sys.path.insert(0, str(REPOSITORY / "tools" / "tests"))
    import unwrap_self

    def native_main(argv=None):
        arguments = sys.argv[1:] if argv is None else list(argv)
        result = RUN([host, *map(str, arguments)], capture_output=True, text=True, errors="backslashreplace")
        sys.stdout.write(result.stdout)
        sys.stderr.write(result.stderr)
        return result.returncode

    def native_unwrap(path, output, verbose=False):
        arguments = [host, str(path), str(output)] + (["--verbose"] if verbose else [])
        result = RUN(arguments, capture_output=True, text=True, errors="backslashreplace")
        lines = result.stdout.splitlines(keepends=True)
        if result.returncode == 0:
            sys.stdout.write("".join(lines[:-1]))
            return int(re.search(r", (\d+) bytes$", lines[-1].strip()).group(1))
        message = result.stderr.strip().split(": ", 2)[-1] if result.stderr.startswith("FAIL: ") else result.stderr.strip()
        error = re.match(r"\[Errno (\d+)\] ", message)
        if error:
            raise OSError(int(error.group(1)), message)
        raise unwrap_self.Refused(message)

    shim = Path(tempfile.mkdtemp(prefix="unwrap-native-")) / "unwrap_self.py"
    shim.write_text(f"import os, sys\nos.execv({host!r}, [{host!r}] + sys.argv[1:])\n")
    unwrap_self.main = native_main
    unwrap_self.unwrap = native_unwrap
    unwrap_self.__file__ = str(shim)
    return unwrap_self


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("usage: test_self_unwrap.py <unwrap_self_host>")
    install(os.path.abspath(sys.argv.pop(1)))
    import test_unwrap_self
    for case in vars(test_unwrap_self).values():
        if isinstance(case, type) and issubclass(case, unittest.TestCase):
            for name, reason in PYTHON_INTERNALS.items():
                if hasattr(case, name):
                    setattr(case, name, unittest.skip("not applicable to the native unwrapper: " + reason)(getattr(case, name)))
    suite = unittest.defaultTestLoader.loadTestsFromModule(test_unwrap_self)
    result = unittest.TextTestRunner(verbosity=1).run(suite)
    sys.exit(0 if result.wasSuccessful() else 1)
