#!/usr/bin/env python3
import argparse
import hashlib
import json
import os
import pathlib
import re
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument("--mode", choices=("all", "libSceAgcDriver"), required=True)
parser.add_argument("--build", type=pathlib.Path, required=True)
parser.add_argument("--output", type=pathlib.Path, required=True)
args = parser.parse_args()

root = pathlib.Path(__file__).resolve().parents[2]
build = args.build.resolve()
library_dir = build / "core/libs/libs"
if args.mode == "all":
    libraries = sorted(library_dir.glob("*.prx"))
else:
    libraries = [library_dir / "libSceAgcDriver.prx"]
if not libraries or any(not path.is_file() for path in libraries):
    sys.exit(f"library output missing for build mode {args.mode}: {library_dir}")

commit = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
tracked_changes = subprocess.run(["git", "diff-index", "--quiet", "HEAD", "--"], cwd=root)
if tracked_changes.returncode != 0:
    sys.exit("tracked source changes are present; refusing to attest a non-committed build")
submodules = []
for line in subprocess.run(["git", "submodule", "status", "--recursive"], cwd=root, check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines():
    match = re.match(r"^([ +-U])([0-9a-f]{40})\s+([^ ]+)(?:\s+\((.*)\))?$", line)
    if not match:
        sys.exit(f"unrecognized submodule status: {line}")
    state, revision, path, branch = match.groups()
    if state != " ":
        sys.exit(f"submodule is not at its recorded revision: {path} ({state})")
    submodules.append({"path": path, "commit": revision})

sdk_path = os.environ.get("IOS_SDK_PATH", "")
target_arch = os.environ.get("IOS_TARGET_ARCH", "arm64")
deployment = os.environ.get("IOS_DEPLOYMENT_TARGET", "18.0")
target_triple = os.environ.get("IOS_TARGET_TRIPLE", f"arm64-apple-ios{deployment}")
if target_arch != "arm64" or target_triple != f"arm64-apple-ios{deployment}":
    sys.exit(f"unexpected target configuration: {target_arch}, {target_triple}, iOS {deployment}")
sdk_version = subprocess.run(["xcrun", "--sdk", "iphoneos", "--show-sdk-version"], cwd=root, check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
if not sdk_path.endswith(".sdk") or "iPhoneOS" not in pathlib.Path(sdk_path).name:
    sys.exit(f"unexpected iOS SDK path: {sdk_path}")

entries = []
for path in libraries:
    archs = subprocess.run(["xcrun", "lipo", "-archs", str(path)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().split()
    if archs != ["arm64"]:
        sys.exit(f"{path.name} has unexpected architecture(s): {archs}")
    build_info = subprocess.run(["xcrun", "vtool", "-show-build", str(path)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
    if not re.search(r"(?im)^\s*platform\s+IOS\s*$", build_info):
        sys.exit(f"{path.name} is not an iPhoneOS Mach-O build:\n{build_info}")
    minos_match = re.search(r"(?im)^\s*minos\s+([0-9]+(?:\.[0-9]+){1,2})\s*$", build_info)
    sdk_match = re.search(r"(?im)^\s*sdk\s+([0-9]+(?:\.[0-9]+){1,2})\s*$", build_info)
    if not minos_match or not sdk_match:
        sys.exit(f"{path.name} has no readable iOS deployment target or SDK:\n{build_info}")
    minos = minos_match.group(1)
    if minos != deployment or sdk_match.group(1) != sdk_version:
        sys.exit(f"{path.name} build metadata differs from selected iOS deployment/SDK: {minos}, {sdk_match.group(1)}")
    load_lines = subprocess.run(["xcrun", "otool", "-L", str(path)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()[1:]
    id_lines = subprocess.run(["xcrun", "otool", "-D", str(path)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()
    install_name = id_lines[1].strip() if len(id_lines) > 1 else ""
    if not install_name:
        sys.exit(f"{path.name} has no Mach-O install name")
    dependencies = sorted({match.group(1) for line in load_lines if (match := re.match(r"\s*(\S+)\s+\(compatibility version", line)) and match.group(1) != install_name})
    symbol_lines = subprocess.run(["xcrun", "nm", "-gU", str(path)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()
    exports = sorted({line.split()[-1] for line in symbol_lines if line.split()})
    if path.name == "libSceAgcDriver.prx" and not exports:
        sys.exit("libSceAgcDriver.prx has no readable external defined symbols")
    data = path.read_bytes()
    entries.append({
        "name": path.name,
        "sha256": hashlib.sha256(data).hexdigest(),
        "size": len(data),
        "architecture": archs,
        "platform": "IOS",
        "minimum_os": minos,
        "sdk_version": sdk_match.group(1),
        "install_name": install_name,
        "dependencies": dependencies,
        "exports": exports if path.name == "libSceAgcDriver.prx" else None,
    })

manifest = {
    "schema": 1,
    "build_mode": args.mode,
    "source_commit": commit,
    "submodules": submodules,
    "target": {
        "architecture": target_arch,
        "triple": target_triple,
        "platform": "IOS",
        "deployment_target": deployment,
        "sdk_path": sdk_path,
        "sdk_version": sdk_version,
    },
    "libraries": entries,
}
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
print(f"Wrote {args.mode} iOS library manifest for {len(entries)} PRX file(s): {args.output}")
