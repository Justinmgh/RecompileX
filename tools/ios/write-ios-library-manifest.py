#!/usr/bin/env python3
import argparse
import hashlib
import json
import os
import pathlib
import subprocess
import sys
from macho_inspect import MachOError, inspect
from submodule_status import parse_submodule_status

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
try:
    submodules = parse_submodule_status(subprocess.run(["git", "submodule", "status", "--recursive"], cwd=root, check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.splitlines())
except ValueError as exc:
    sys.exit(str(exc))

sdk_path = os.environ.get("IOS_SDK_PATH", "")
target_arch = os.environ.get("IOS_TARGET_ARCH", "arm64")
deployment = os.environ.get("IOS_DEPLOYMENT_TARGET", "18.0")
target_triple = os.environ.get("IOS_TARGET_TRIPLE", f"arm64-apple-ios{deployment}")
if target_arch != "arm64" or target_triple != f"arm64-apple-ios{deployment}":
    sys.exit(f"unexpected target configuration: {target_arch}, {target_triple}, iOS {deployment}")
sdk_path = os.environ.get("IOS_SDK_PATH", "")
sdk_version = os.environ.get("IOS_SDK_VERSION", "")
if not sdk_version:
    sys.exit("IOS_SDK_VERSION must come from the build's iPhoneOS SDK metadata")
if not sdk_path or not sdk_path.endswith(".sdk") or "iPhoneOS" not in pathlib.Path(sdk_path).name:
    sys.exit(f"unexpected iOS SDK path: {sdk_path}")

entries = []
for path in libraries:
    data = path.read_bytes()
    try:
        slices = inspect(data)
    except MachOError as exc:
        sys.exit(f"{path.name} is not a valid Mach-O binary: {exc}")
    if len(slices) != 1 or slices[0]["architecture"] != "arm64":
        sys.exit(f"{path.name} has unexpected architecture(s)")
    info = slices[0]
    if info["platform"] != "IOS":
        sys.exit(f"{path.name} is not an iPhoneOS Mach-O build")
    minos = info["minimum_os"]
    if not minos or not info["sdk_version"]:
        sys.exit(f"{path.name} has no readable iOS deployment target or SDK")
    if minos != deployment or info["sdk_version"] != sdk_version:
        sys.exit(f"{path.name} build metadata differs from selected iOS deployment/SDK: {minos}, {info['sdk_version']}")
    install_name = info["install_name"]
    if not install_name:
        sys.exit(f"{path.name} has no Mach-O install name")
    archs = [info["architecture"]]
    dependencies = info["dependencies"]
    exports = info["exports"]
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
        "sdk_version": info["sdk_version"],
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
