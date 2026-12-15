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
    sys.path.insert(0, str(root / "tools/ios/tests"))
    sys.path.insert(0, str(root / "tools/ios"))
    from test_macho_inspect import fixture
    from macho_inspect import inspect
    baseline_prx = fixture(install="@rpath/libSceAgcDriver.prx", symbol="_sceAgcCreateShader")
    relocation_exports = ("_9M1E1rWbprA", "_B5UaduP2azc")
    target_exports = ("_sceAgcCreateShader", *relocation_exports)
    target_prx = fixture(install="@rpath/libSceAgcDriver.prx", symbols=target_exports)
    metadata = {"architecture": ["arm64"], "platform": "IOS", "minimum_os": "18.0", "sdk_version": "26.6", "install_name": "@rpath/libSceAgcDriver.prx", "dependencies": ["@rpath/libc.prx"]}
    baseline_entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(baseline_prx).hexdigest(), "size": len(baseline_prx), **metadata, "exports": ["_sceAgcCreateShader"]}
    target_entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(target_prx).hexdigest(), "size": len(target_prx), **metadata, "exports": sorted(target_exports)}
    provenance_repo = work / "provenance-repo"
    provenance_repo.mkdir()
    def git(*args):
        return subprocess.run(["git", "-C", str(provenance_repo), *args], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
    git("init", "-q")
    git("config", "user.email", "fixture@example.invalid")
    git("config", "user.name", "Fixture")
    native = provenance_repo / "core/libs/prx/libSceAgcDriver"
    native.mkdir(parents=True)
    (native / "Driver.cpp").write_text("baseline\n", encoding="utf-8")
    git("add", ".")
    git("commit", "-qm", "baseline")
    baseline_commit = git("rev-parse", "HEAD")
    (provenance_repo / ".gitignore").write_text("build/\n", encoding="utf-8")
    installer = provenance_repo / "tools/install-debian13-deps.sh"
    installer.parent.mkdir(parents=True)
    installer.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
    tooling = provenance_repo / "tools/ios/build-codemagic-libraries.sh"
    tooling.parent.mkdir(parents=True)
    tooling.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
    ownership_header = provenance_repo / "core/shader/recompiler/Optimization/include/Optimization/ResourceProgram.hpp"
    ownership_header.parent.mkdir(parents=True)
    ownership_header.write_text("prepared invocation owns relocated user data\n", encoding="utf-8")
    static_buffer_test = provenance_repo / "core/libs/prx/libSceAgc/tests/StaticBuffer.cpp"
    static_buffer_test.parent.mkdir(parents=True)
    static_buffer_test.write_text("uses the runtime static table accessor\n", encoding="utf-8")
    (native / "Driver.cpp").write_text("target\n", encoding="utf-8")
    git("add", ".")
    git("commit", "-qm", "allowed build tooling and AGC change")
    source_commit = git("rev-parse", "HEAD")
    target_manifest = {"schema": 1, "build_mode": "libSceAgcDriver", "source_commit": source_commit, "submodules": [], "target": {"architecture": "arm64", "triple": "arm64-apple-ios18.0", "platform": "IOS", "deployment_target": "18.0", "sdk_path": "/Applications/Xcode.app/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS26.6.sdk", "sdk_version": "26.6"}, "libraries": [target_entry]}
    baseline_manifest = {"schema": 1, "build_mode": "all", "source_commit": baseline_commit, "submodules": [], "target": target_manifest["target"], "libraries": [baseline_entry]}
    manifest_path = "Payload/Dreaming.app/RecompileXBuildManifest.json"
    ipa_path = work / "Dreaming.ipa"
    output_path = work / "Dreaming-retargeted.ipa"
    target_manifest_path = work / "target-manifest.json"
    target_manifest_path.write_text(json.dumps(target_manifest), encoding="utf-8")
    replacement_path = work / "libSceAgcDriver.prx"
    replacement_path.write_bytes(target_prx)
    original_members = {"Payload/Dreaming.app/RxPlayer": b"player", "Payload/Dreaming.app/Frameworks/Game.dylib": b"game", "Payload/Dreaming.app/Frameworks/libSceAgcDriver.prx": baseline_prx, "Payload/Dreaming.app/Frameworks/libSceUserService.prx": fixture(install="@rpath/libSceUserService.prx", symbol="_sceUserServiceInit"), "Payload/Dreaming.app/Frameworks/librx_runtime.dylib": b"runtime", "Payload/Dreaming.app/Frameworks/libMoltenVK.dylib": b"moltenvk", manifest_path: json.dumps(baseline_manifest).encode()}
    with zipfile.ZipFile(ipa_path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in original_members.items():
            archive.writestr(name, content)
    environment = dict(os.environ)
    result = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(target_manifest_path), "--replacement", str(replacement_path), "--output", str(output_path), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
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
    incompatible = fixture(dependency="@rpath/extra.prx", install="@rpath/libSceAgcDriver.prx", symbols=target_exports)
    incompatible_path = work / "incompatible.prx"
    incompatible_path.write_bytes(incompatible)
    incompatible_manifest = dict(target_manifest)
    incompatible_manifest["libraries"] = [dict(target_entry, sha256=hashlib.sha256(incompatible).hexdigest(), size=len(incompatible))]
    incompatible_manifest_path = work / "incompatible-manifest.json"
    incompatible_manifest_path.write_text(json.dumps(incompatible_manifest), encoding="utf-8")
    failed = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(incompatible_manifest_path), "--replacement", str(incompatible_path), "--output", str(failed_output), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if failed.returncode == 0 or failed_output.exists() or "dependencies" not in failed.stderr:
        sys.exit("incompatible dependency fixture was not rejected")
    incompatible_exports = (
        ("removed", fixture(install="@rpath/libSceAgcDriver.prx", symbols=relocation_exports), "removes or renames"),
        ("renamed", fixture(install="@rpath/libSceAgcDriver.prx", symbols=("_sceAgcCreateShaderRenamed", *relocation_exports)), "removes or renames"),
        ("unapproved-added", fixture(install="@rpath/libSceAgcDriver.prx", symbols=(*target_exports, "_unapproved")), "unapproved"),
    )
    for label, binary, message in incompatible_exports:
        variant_path = work / f"{label}.prx"
        variant_path.write_bytes(binary)
        observed = inspect(binary)[0]
        observed["architecture"] = [observed["architecture"]]
        entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **observed}
        manifest = dict(target_manifest, libraries=[entry])
        manifest_path_variant = work / f"{label}-manifest.json"
        manifest_path_variant.write_text(json.dumps(manifest), encoding="utf-8")
        output_variant = work / f"{label}.ipa"
        result_variant = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(manifest_path_variant), "--replacement", str(variant_path), "--output", str(output_variant), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if result_variant.returncode == 0 or output_variant.exists() or message not in result_variant.stderr:
            sys.exit(f"{label} export change was not rejected: {result_variant.stdout}\n{result_variant.stderr}")
    incompatible_metadata = (
        ("architecture", fixture(cpu=0x01000007, install="@rpath/libSceAgcDriver.prx", symbols=target_exports), "single-architecture arm64"),
        ("platform", fixture(platform=1, install="@rpath/libSceAgcDriver.prx", symbols=target_exports), "iPhoneOS"),
        ("minimum_os", fixture(minimum=17 << 16, install="@rpath/libSceAgcDriver.prx", symbols=target_exports), "minimum_os"),
        ("sdk_version", fixture(sdk=(26 << 16) | (7 << 8), install="@rpath/libSceAgcDriver.prx", symbols=target_exports), "sdk_version"),
        ("install_name", fixture(install="@rpath/incompatible.prx", symbols=target_exports), "install_name"),
    )
    for label, binary, message in incompatible_metadata:
        variant_path = work / f"metadata-{label}.prx"
        variant_path.write_bytes(binary)
        observed = inspect(binary)[0]
        observed["architecture"] = [observed["architecture"]]
        entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **observed}
        manifest = dict(target_manifest, libraries=[entry])
        manifest_path_variant = work / f"metadata-{label}-manifest.json"
        manifest_path_variant.write_text(json.dumps(manifest), encoding="utf-8")
        output_variant = work / f"metadata-{label}.ipa"
        result_variant = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(manifest_path_variant), "--replacement", str(variant_path), "--output", str(output_variant), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if result_variant.returncode == 0 or output_variant.exists() or message not in result_variant.stderr:
            sys.exit(f"incompatible {label} metadata was not rejected: {result_variant.stdout}\n{result_variant.stderr}")
    unrelated = provenance_repo / "core/libs/prx/libSceUserService/Service.cpp"
    unrelated.parent.mkdir(parents=True)
    unrelated.write_text("native change\n", encoding="utf-8")
    git("add", ".")
    git("commit", "-qm", "unrelated native change")
    incompatible_source_manifest = dict(target_manifest, source_commit=git("rev-parse", "HEAD"))
    incompatible_source_path = work / "incompatible-source-manifest.json"
    incompatible_source_path.write_text(json.dumps(incompatible_source_manifest), encoding="utf-8")
    provenance_output = work / "Dreaming-incompatible-source.ipa"
    rejected_source = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(incompatible_source_path), "--replacement", str(replacement_path), "--output", str(provenance_output), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if rejected_source.returncode == 0 or provenance_output.exists() or "outside the AGC" not in rejected_source.stderr:
        sys.exit("unrelated native source change was not rejected")
    incompatible_baseline = work / "incompatible-baseline.json"
    rejected_baseline = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(ipa_path), "--source-commit", baseline_commit, "--target-manifest", str(incompatible_source_path), "--output", str(incompatible_baseline), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if rejected_baseline.returncode == 0 or incompatible_baseline.exists() or "outside the AGC" not in rejected_baseline.stderr:
        sys.exit("baseline generator accepted an unrelated native source change")
    public_compiler_header = provenance_repo / "core/shader/recompiler/Recompiler.hpp"
    public_compiler_header.parent.mkdir(parents=True, exist_ok=True)
    public_compiler_header.write_text("incompatible public compiler API change\n", encoding="utf-8")
    agc_production_source = provenance_repo / "core/libs/prx/libSceAgc/Misc/src/StaticBuffer.cpp"
    agc_production_source.parent.mkdir(parents=True)
    agc_production_source.write_text("incompatible libSceAgc production change\n", encoding="utf-8")
    git("add", ".")
    git("commit", "-qm", "incompatible shared and adjacent library changes")
    incompatible_shared_commit = git("rev-parse", "HEAD")
    incompatible_shared_manifest = dict(target_manifest, source_commit=incompatible_shared_commit)
    incompatible_shared_manifest_path = work / "incompatible-shared-manifest.json"
    incompatible_shared_manifest_path.write_text(json.dumps(incompatible_shared_manifest), encoding="utf-8")
    shared_output = work / "Dreaming-incompatible-shared.ipa"
    rejected_shared = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(incompatible_shared_manifest_path), "--replacement", str(replacement_path), "--output", str(shared_output), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if rejected_shared.returncode == 0 or shared_output.exists() or "outside the AGC" not in rejected_shared.stderr:
        sys.exit("replacement accepted a public shader compiler header or adjacent production-library change")
    shared_baseline = work / "incompatible-shared-baseline.json"
    rejected_shared_baseline = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(ipa_path), "--source-commit", baseline_commit, "--target-manifest", str(incompatible_shared_manifest_path), "--output", str(shared_baseline), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if rejected_shared_baseline.returncode == 0 or shared_baseline.exists() or "outside the AGC" not in rejected_shared_baseline.stderr:
        sys.exit("baseline generator accepted a public shader compiler header or adjacent production-library change")
    git("checkout", "--orphan", "disconnected-history")
    git("rm", "-rf", ".")
    (provenance_repo / "README.md").write_text("unrelated history\n", encoding="utf-8")
    git("add", "README.md")
    git("commit", "-qm", "disconnected")
    disconnected_manifest = dict(target_manifest, source_commit=git("rev-parse", "HEAD"))
    disconnected_path = work / "disconnected-manifest.json"
    disconnected_path.write_text(json.dumps(disconnected_manifest), encoding="utf-8")
    disconnected_output = work / "Dreaming-disconnected.ipa"
    disconnected = subprocess.run([sys.executable, str(script), "--ipa", str(ipa_path), "--target-manifest", str(disconnected_path), "--replacement", str(replacement_path), "--output", str(disconnected_output), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if disconnected.returncode == 0 or disconnected_output.exists() or "not a descendant" not in disconnected.stderr:
        sys.exit("replacement accepted a target from a disconnected source history")
    legacy_path = work / "legacy.ipa"
    with zipfile.ZipFile(legacy_path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in original_members.items():
            if name != manifest_path:
                archive.writestr(name, content)
    baseline_path = work / "legacy-baseline.json"
    baseline_result = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(legacy_path), "--source-commit", baseline_commit, "--target-manifest", str(target_manifest_path), "--output", str(baseline_path), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if baseline_result.returncode != 0:
        sys.exit(f"legacy baseline fixture failed: {baseline_result.stdout}\n{baseline_result.stderr}")
    legacy_output = work / "legacy-repacked.ipa"
    legacy_repack = subprocess.run([sys.executable, str(script), "--ipa", str(legacy_path), "--base-manifest", str(baseline_path), "--target-manifest", str(target_manifest_path), "--replacement", str(replacement_path), "--output", str(legacy_output), "--repository", str(provenance_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if legacy_repack.returncode != 0:
        sys.exit(f"legacy IPA fixture failed: {legacy_repack.stdout}\n{legacy_repack.stderr}")
print("IPA replacement fixtures passed: two approved additive exports, removal/rename/unapproved export rejection, incompatible metadata rejection, ZIP integrity, exact PRX bytes, unchanged game/player/runtime/library members, embedded provenance update and legacy baseline generation/repack")
