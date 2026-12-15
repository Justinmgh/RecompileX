import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from submodule_status import parse_submodule_status


revision = "946e05a9212976626a9f5e52f29c0a7202871f29"
cases = [
    (f" {revision} 3rdparty/LibAtrac9", "3rdparty/LibAtrac9"),
    (f" {revision} 3rdparty/LibAtrac9 (heads/master)", "3rdparty/LibAtrac9"),
    (f" {revision} nested/submodule (remotes/origin/HEAD)", "nested/submodule"),
]
for line, path in cases:
    assert parse_submodule_status([line]) == [{"path": path, "commit": revision}]
for state in ("-", "+", "U"):
    try:
        parse_submodule_status([f"{state}{revision} path (description)"])
    except ValueError:
        pass
    else:
        raise AssertionError(f"submodule state {state!r} was accepted")
for line in (f"x{revision} path", f" {revision[:39]} path", "unrecognized"):
    try:
        parse_submodule_status([line])
    except ValueError:
        pass
    else:
        raise AssertionError(f"malformed status was accepted: {line}")
print("submodule status fixtures passed: initialized descriptions and uninitialized, mismatched, conflicted and malformed states")
