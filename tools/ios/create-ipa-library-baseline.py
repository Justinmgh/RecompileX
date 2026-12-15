#!/usr/bin/env python3
import argparse
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import tempfile
import zipfile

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
allowed = ("core/libs/prx/libSceAgcDriver/", "tools/ios/", "docs/", "AGENTS.md", "codemagic.yaml", "CMakeLists.txt", ".github/workflows/ios-libs.yml")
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
    staged_file = tempfile.NamedTemporaryFile(prefix="recompilex-ipa-baseline-", suffix=".prx", delete=False)
    staged = pathlib.Path(staged_file.name)
    staged_file.write(binary)
    staged_file.close()
    try:
        archs = subprocess.run(["xcrun", "lipo", "-archs", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().split()
        build_info = subprocess.run(["xcrun", "vtool", "-show-build", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
        minos_match = re.search(r"(?im)^\s*minos\s+([0-9]+(?:\.[0-9]+){1,2})\s*$", build_info)
        sdk_match = re.search(r"(?im)^\s*sdk\s+([0-9]+(?:\.[0-9]+){1,2})\s*$", build_info)
        if archs != ["arm64"] or not re.search(r"(?im)^\s*platform\s+IOS\s*$", build_info) or not minos_match or not sdk_match:
            sys.exit(f"base IPA library is not a verifiable arm64 iPhoneOS binary: {name}")
        if name.endswith("libSceAgcDriver.prx") and sdk_match.group(1) != target["target"]["sdk_version"]:
            sys.exit(f"base AGC PRX SDK {sdk_match.group(1)} differs from targeted build SDK {target['target']['sdk_version']}")
        id_lines = subprocess.run(["xcrun", "otool", "-D", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()
        install_name = id_lines[1].strip() if len(id_lines) > 1 else ""
        if not install_name:
            sys.exit(f"base IPA library has no Mach-O install name: {name}")
        load_lines = subprocess.run(["xcrun", "otool", "-L", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()[1:]
        dependencies = sorted({match.group(1) for line in load_lines if (match := re.match(r"\s*(\S+)\s+\(compatibility version", line)) and match.group(1) != install_name})
        symbol_lines = subprocess.run(["xcrun", "nm", "-gU", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines() if name.endswith("libSceAgcDriver.prx") else []
        exports = sorted({line.split()[-1] for line in symbol_lines if line.split()}) if name.endswith("libSceAgcDriver.prx") else None
        entry = {"name": pathlib.PurePosixPath(name).name, "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), "architecture": archs, "platform": "IOS", "minimum_os": minos_match.group(1), "sdk_version": sdk_match.group(1), "install_name": install_name, "dependencies": dependencies, "exports": exports}
        entries.append(entry)
    finally:
        staged.unlink(missing_ok=True)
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
