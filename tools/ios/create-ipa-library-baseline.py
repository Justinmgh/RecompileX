#!/usr/bin/env python3
import argparse
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import zipfile
from macho_inspect import MachOError, inspect

parser = argparse.ArgumentParser()
parser.add_argument("--ipa", type=pathlib.Path, required=True)
parser.add_argument("--source-commit", required=True)
parser.add_argument("--target-manifest", type=pathlib.Path, required=True)
parser.add_argument("--output", type=pathlib.Path, required=True)
parser.add_argument("--repository", type=pathlib.Path, default=pathlib.Path(__file__).resolve().parents[2])
args = parser.parse_args()
if not re.fullmatch(r"[0-9a-f]{40}", args.source_commit):
    sys.exit("--source-commit must be the full commit SHA recorded for the Codemagic build that produced the base IPA")
ipa_path = args.ipa.resolve()
target = json.loads(args.target_manifest.read_text(encoding="utf-8"))
if target.get("schema") != 1 or target.get("build_mode") != "libSceAgcDriver":
    sys.exit("--target-manifest must come from the targeted libSceAgcDriver build")
repository = args.repository.resolve()
subprocess.run(["git", "-C", str(repository), "cat-file", "-e", f"{args.source_commit}^{{commit}}"], check=True)
if subprocess.run(["git", "-C", str(repository), "merge-base", "--is-ancestor", args.source_commit, target["source_commit"]]).returncode != 0:
    sys.exit("base IPA source revision is not an ancestor of the targeted library build")
if subprocess.run(["git", "-C", str(repository), "diff", "--quiet", args.source_commit, target["source_commit"], "--", "3rdparty"]).returncode != 0:
    sys.exit("third-party dependency revisions changed since the base IPA; use a full compatible library build")
changed = subprocess.run(["git", "-C", str(repository), "diff", "--name-only", args.source_commit, target["source_commit"]], check=True, text=True, stdout=subprocess.PIPE).stdout.splitlines()
allowed = ("core/libs/prx/libSceAgcDriver/", "core/shader/recompiler/Optimization/include/Optimization/ResourceProgram.hpp", "core/libs/prx/libSceAgc/tests/StaticBuffer.cpp", "tools/ios/", "tools/install-debian13-deps.sh", "docs/", "AGENTS.md", "codemagic.yaml", "CMakeLists.txt", ".gitignore", ".github/workflows/ios-libs.yml")
if any(not any(path == prefix or path.startswith(prefix) for prefix in allowed) for path in changed):
    sys.exit("source changes since the base IPA include files outside the AGC library/build tooling; use a full library and player build")
if not zipfile.is_zipfile(ipa_path):
    sys.exit("base IPA is not a valid ZIP archive")
with zipfile.ZipFile(ipa_path) as archive:
    names = [item.filename for item in archive.infolist()]
    if len(set(names)) != len(names):
        sys.exit("base IPA has duplicate ZIP paths")
    corrupt_member = archive.testzip()
    if corrupt_member is not None:
        sys.exit(f"base IPA fails ZIP integrity validation at {corrupt_member}")
    prx = [item for item in archive.infolist() if re.fullmatch(r"Payload/[^/]+\.app/Frameworks/libSceAgcDriver\.prx", item.filename)]
    game = [item for item in archive.infolist() if item.filename.endswith("/Frameworks/Game.dylib")]
    player = [item for item in archive.infolist() if re.fullmatch(r"Payload/[^/]+\.app/RxPlayer", item.filename)]
    runtime = [item for item in archive.infolist() if item.filename.endswith("/Frameworks/librx_runtime.dylib")]
    moltenvk = [item for item in archive.infolist() if item.filename.endswith("/Frameworks/libMoltenVK.dylib")]
    if len(prx) != 1 or len(game) != 1 or len(player) != 1 or len(runtime) != 1 or len(moltenvk) != 1:
        sys.exit("base IPA must contain one player, Game.dylib, runtime, MoltenVK and libSceAgcDriver PRX")
    binaries = [(item.filename, archive.read(item)) for item in archive.infolist() if item.filename.endswith(".prx")]

entries = []
for name, binary in binaries:
    try:
        slices = inspect(binary)
    except MachOError as exc:
        sys.exit(f"base IPA library is not a valid Mach-O binary ({name}): {exc}")
    if len(slices) != 1 or slices[0]["architecture"] != "arm64":
        sys.exit(f"base IPA library is not a single-architecture arm64 binary: {name}")
    info = slices[0]
    if info["platform"] != "IOS" or not info["minimum_os"] or not info["sdk_version"]:
        sys.exit(f"base IPA library is not a verifiable arm64 iPhoneOS binary: {name}")
    if not info["install_name"]:
        sys.exit(f"base IPA library has no Mach-O install name: {name}")
    if name.endswith("libSceAgcDriver.prx") and info["sdk_version"] != target["target"]["sdk_version"]:
        sys.exit(f"base AGC PRX SDK {info['sdk_version']} differs from targeted build SDK {target['target']['sdk_version']}")
    info["architecture"] = [info["architecture"]]
    entry = {"name": pathlib.PurePosixPath(name).name, "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **info}
    if not name.endswith("libSceAgcDriver.prx"):
        entry["exports"] = None
    entries.append(entry)
agc_entries = [entry for entry in entries if entry["name"] == "libSceAgcDriver.prx"]
if len(agc_entries) != 1 or agc_entries[0]["minimum_os"] != target["target"]["deployment_target"] or agc_entries[0]["sdk_version"] != target["target"]["sdk_version"]:
    sys.exit("base AGC PRX deployment target or SDK differs from the targeted build")
manifest = {
    "schema": 1,
    "build_mode": "all",
    "source_commit": args.source_commit,
    "source_revision_provenance": "operator-supplied Codemagic build revision; binary hashes and Mach-O metadata independently inspected",
    "submodules": target["submodules"],
    "target": target["target"],
    "libraries": entries,
}
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
print(f"Wrote legacy IPA baseline with {len(entries)} inspected PRX binaries: {args.output}")
print("The base commit was supplied from the producing Codemagic run; the old IPA itself does not cryptographically record that revision.")
