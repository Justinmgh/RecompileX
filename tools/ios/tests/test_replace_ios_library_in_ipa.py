import hashlib
import json
import os
import pathlib
import subprocess
import sys
import tempfile
import zipfile

root = pathlib.Path(__file__).resolve().parents[3]
script = root / "tools/ios/replace-ios-library-in-ipa.py"
baseline_script = root / "tools/ios/create-ipa-library-baseline.py"
with tempfile.TemporaryDirectory(prefix="recompilex-ipa-test-") as temporary:
    work = pathlib.Path(temporary)
    fake_bin = work / "bin"
    fake_bin.mkdir()
    fake_xcrun = fake_bin / "xcrun"
    fake_xcrun.write_text("#!/usr/bin/env python3\nimport os, pathlib, sys\nargs=sys.argv[1:]\nif args[0] == 'lipo': print('arm64')\nelif args[0] == 'vtool': print('platform IOS\\nminos 18.0\\nsdk 26.6')\nelif args[0] == 'otool' and args[1] == '-L': print(args[-1] + ':\\n @rpath/libSceAgcDriver.prx (compatibility version 0.0.0, current version 0.0.0)\\n @rpath/libc.prx (compatibility version 0.0.0, current version 0.0.0)' + ('\\n @rpath/extra.prx (compatibility version 0.0.0, current version 0.0.0)' if os.environ.get('FAKE_TARGET_DEP') == '1' and 'target' in pathlib.Path(args[-1]).name else ''))\nelif args[0] == 'otool' and args[1] == '-D': print(args[-1] + ':\\n@rpath/libSceAgcDriver.prx')\nelif args[0] == 'nm': print('0000000000000000 T _sceAgcCreateShader')\nelse: sys.exit('unexpected xcrun arguments: ' + repr(args))\n", encoding="utf-8")
    fake_xcrun.chmod(0o755)
    baseline_prx = b"baseline-prx-fixture"
    target_prx = b"target-prx-fixture"
    metadata = {"architecture": ["arm64"], "platform": "IOS", "minimum_os": "18.0", "sdk_version": "26.6", "install_name": "@rpath/libSceAgcDriver.prx", "dependencies": ["@rpath/libc.prx"], "exports": ["_sceAgcCreateShader"]}
    baseline_entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(baseline_prx).hexdigest(), "size": len(baseline_prx), **metadata}
    target_entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(target_prx).hexdigest(), "size": len(target_prx), **metadata}
    source_commit = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, check=True, text=True, stdout=subprocess.PIPE).stdout.strip()
    target_manifest = {"schema": 1, "build_mode": "libSceAgcDriver", "source_commit": source_commit, "submodules": [], "target": {"architecture": "arm64", "triple": "arm64-apple-ios18.0", "platform": "IOS", "deployment_target": "18.0", "sdk_path": "/Applications/Xcode.app/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS26.6.sdk", "sdk_version": "26.6"}, "libraries": [target_entry]}
    baseline_manifest = {"schema": 1, "build_mode": "all", "source_commit": source_commit, "submodules": [], "target": target_manifest["target"], "libraries": [baseline_entry]}
    manifest_path = "Payload/Dreaming.app/RecompileXBuildManifest.json"
    ipa_path = work / "Dreaming.ipa"
    output_path = work / "Dreaming-retargeted.ipa"
    target_manifest_path = work / "target-manifest.json"
    target_manifest_path.write_text(json.dumps(target_manifest), encoding="utf-8")
    replacement_path = work / "libSceAgcDriver.prx"
    replacement_path.write_bytes(target_prx)
    original_members = {"Payload/Dreaming.app/RxPlayer": b"player", "Payload/Dreaming.app/Frameworks/Game.dylib": b"game", "Payload/Dreaming.app/Frameworks/libSceAgcDriver.prx": baseline_prx, "Payload/Dreaming.app/Frameworks/libSceUserService.prx": b"unchanged-library", "Payload/Dreaming.app/Frameworks/librx_runtime.dylib": b"runtime", "Payload/Dreaming.app/Frameworks/libMoltenVK.dylib": b"moltenvk", manifest_path: json.dumps(baseline_manifest).encode()}
    with zipfile.ZipFile(ipa_path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in original_members.items():
            archive.writestr(name, content)
    environment = dict(os.environ)
    environment["PATH"] = str(fake_bin) + os.pathsep + environment["PATH"]
    result = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(target_manifest_path), "--replacement", str(replacement_path), "--output", str(output_path)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode != 0:
        sys.exit(f"repack fixture failed: {result.stdout}\n{result.stderr}")
    with zipfile.ZipFile(output_path) as archive:
        if archive.testzip() is not None:
            sys.exit("output fixture ZIP failed integrity validation")
        for name, content in original_members.items():
            expected = target_prx if name.endswith("/libSceAgcDriver.prx") else content
            if name == manifest_path:
                continue
            if archive.read(name) != expected:
                sys.exit(f"unexpected content for {name}")
        updated_manifest = json.loads(archive.read(manifest_path))
        if updated_manifest["build_mode"] != "repacked" or updated_manifest["libraries"][0]["sha256"] != hashlib.sha256(target_prx).hexdigest():
            sys.exit("embedded manifest was not updated for the replacement PRX")
    failed_output = work / "Dreaming-incompatible.ipa"
    environment["FAKE_TARGET_DEP"] = "1"
    failed = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(target_manifest_path), "--replacement", str(replacement_path), "--output", str(failed_output)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if failed.returncode == 0 or failed_output.exists() or "dependencies" not in failed.stderr:
        sys.exit("incompatible dependency fixture was not rejected")
    legacy_path = work / "legacy.ipa"
    with zipfile.ZipFile(legacy_path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in original_members.items():
            if name != manifest_path:
                archive.writestr(name, content)
    baseline_path = work / "legacy-baseline.json"
    baseline_result = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(legacy_path), "--source-commit", source_commit, "--target-manifest", str(target_manifest_path), "--output", str(baseline_path), "--repository", str(root)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if baseline_result.returncode != 0:
        sys.exit(f"legacy baseline fixture failed: {baseline_result.stdout}\n{baseline_result.stderr}")
    environment.pop("FAKE_TARGET_DEP", None)
    legacy_output = work / "legacy-repacked.ipa"
    legacy_repack = subprocess.run([sys.executable, str(script), "--ipa", str(legacy_path), "--base-manifest", str(baseline_path), "--target-manifest", str(target_manifest_path), "--replacement", str(replacement_path), "--output", str(legacy_output), "--repository", str(root)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if legacy_repack.returncode != 0:
        sys.exit(f"legacy IPA fixture failed: {legacy_repack.stdout}\n{legacy_repack.stderr}")
print("IPA replacement fixtures passed: ZIP integrity, exact PRX bytes, unchanged game/player/runtime/library members, embedded provenance update, ABI mismatch rejection and legacy baseline generation/repack")
