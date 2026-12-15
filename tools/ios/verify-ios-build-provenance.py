#!/usr/bin/env python3
import os
import pathlib
import re
import sys
from submodule_status import validate_checkout

root = pathlib.Path(__file__).resolve().parents[2]
try:
    commit, submodules = validate_checkout(root)
except (ValueError, OSError) as exc:
    sys.exit(str(exc))
architecture = os.environ.get("IOS_TARGET_ARCH", "arm64")
deployment = os.environ.get("IOS_DEPLOYMENT_TARGET", "18.0")
triple = os.environ.get("IOS_TARGET_TRIPLE", f"arm64-apple-ios{deployment}")
sdk_path = os.environ.get("IOS_SDK_PATH", "")
sdk_version = os.environ.get("IOS_SDK_VERSION", "")
if architecture != "arm64" or triple != f"arm64-apple-ios{deployment}":
    sys.exit(f"unexpected target configuration: {architecture}, {triple}, iOS {deployment}")
if not re.fullmatch(r"[0-9]+(?:\.[0-9]+){1,2}", deployment):
    sys.exit(f"invalid iOS deployment target: {deployment}")
if not sdk_path or not pathlib.Path(sdk_path).is_dir() or "iPhoneOS" not in pathlib.Path(sdk_path).name or not sdk_path.endswith(".sdk"):
    sys.exit(f"unexpected or unavailable iPhoneOS SDK path: {sdk_path}")
if not re.fullmatch(r"[0-9]+(?:\.[0-9]+){1,2}", sdk_version):
    sys.exit(f"invalid iPhoneOS SDK version: {sdk_version}")
print(f"Validated build provenance: {commit}; {len(submodules)} recursive submodules; arm64 iPhoneOS {deployment}, SDK {sdk_version}")
