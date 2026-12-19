import hashlib
import json
import os
import pathlib
import plistlib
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
    from ipa_compatibility import LIBC_ADDITIVE_EXPORTS
    from recompilex_branding import ICON_FILES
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
    auxiliary_prx = fixture(install="@rpath/libSceUserService.prx", symbol="_sceUserServiceInit")
    auxiliary_info = inspect(auxiliary_prx)[0]
    auxiliary_info["architecture"] = [auxiliary_info["architecture"]]
    auxiliary_entry = {"name": "libSceUserService.prx", "sha256": hashlib.sha256(auxiliary_prx).hexdigest(), "size": len(auxiliary_prx), **auxiliary_info, "exports": None}
    baseline_manifest = {"schema": 1, "build_mode": "all", "source_commit": baseline_commit, "submodules": [], "target": target_manifest["target"], "libraries": [baseline_entry, auxiliary_entry]}
    manifest_path = "Payload/Dreaming.app/RecompileXBuildManifest.json"
    ipa_path = work / "Dreaming.ipa"
    output_path = work / "Dreaming-retargeted.ipa"
    target_manifest_path = work / "target-manifest.json"
    target_manifest_path.write_text(json.dumps(target_manifest), encoding="utf-8")
    replacement_path = work / "libSceAgcDriver.prx"
    replacement_path.write_bytes(target_prx)
    app_info_path = "Payload/Dreaming.app/Info.plist"
    original_members = {app_info_path: plistlib.dumps({"CFBundleExecutable": "RxPlayer", "CFBundleIdentifier": "com.recompilex.player", "CFBundleName": "RxPlayer", "CFBundleDisplayName": "RxPlayer"}), "Payload/Dreaming.app/RxPlayer": b"player", "Payload/Dreaming.app/Frameworks/Game.dylib": b"game", "Payload/Dreaming.app/Frameworks/libSceAgcDriver.prx": baseline_prx, "Payload/Dreaming.app/Frameworks/libSceUserService.prx": auxiliary_prx, "Payload/Dreaming.app/Frameworks/librx_runtime.dylib": b"runtime", "Payload/Dreaming.app/Frameworks/libMoltenVK.dylib": b"moltenvk", manifest_path: json.dumps(baseline_manifest).encode()}
    with zipfile.ZipFile(ipa_path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in original_members.items():
            archive.writestr(name, content)
    environment = dict(os.environ)
    unbranded_ipa = ipa_path
    ipa_path = work / "Dreaming-RecompileX-branded.ipa"
    branding_zip = work / "Dreaming-RecompileX-branded.zip"
    branding_result = subprocess.run([sys.executable, str(root / "tools/ios/brand-unsigned-ipa.py"), "--ipa", str(unbranded_ipa), "--output", str(ipa_path), "--zip-output", str(branding_zip)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if branding_result.returncode != 0:
        sys.exit(f"targeted replacement branding fixture failed: {branding_result.stdout}\n{branding_result.stderr}")
    with zipfile.ZipFile(ipa_path) as archive:
        original_members = {name: archive.read(name) for name in archive.namelist()}
    if not set(f"Payload/Dreaming.app/{name}" for name in ICON_FILES).issubset(original_members):
        sys.exit("branding utility did not add its icon files before targeted replacement")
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
        if updated_manifest["build_mode"] != "repacked" or updated_manifest["libraries"][0]["sha256"] != hashlib.sha256(target_prx).hexdigest() or updated_manifest["libraries"][0]["exports"] != target_manifest["libraries"][0]["exports"]:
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
        sys.exit(f"baseline generator accepted an unrelated native source change: {rejected_baseline.stdout}\n{rejected_baseline.stderr}")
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

    libc_repo = work / "libc-repo"
    libc_repo.mkdir()
    def libc_git(*args):
        return subprocess.run(["git", "-C", str(libc_repo), *args], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
    libc_git("init", "-q")
    libc_git("config", "user.email", "fixture@example.invalid")
    libc_git("config", "user.name", "Fixture")
    libc_tools = libc_repo / "tools/ios"
    libc_tools.mkdir(parents=True)
    for tool_name in ("write-ios-library-manifest.py", "macho_inspect.py", "submodule_status.py"):
        source_tool = root / "tools/ios" / tool_name
        (libc_tools / tool_name).write_bytes(source_tool.read_bytes())
    (libc_repo / ".gitignore").write_text("build-ios-libc-targeted/\n__pycache__/\n", encoding="utf-8")
    libc_source = libc_repo / "core/libs/prx/libc/src/LocaleSupport.cpp"
    libc_source.parent.mkdir(parents=True)
    libc_source.write_text("baseline locale implementation\n", encoding="utf-8")
    libc_git("add", ".")
    libc_git("commit", "-qm", "full library baseline")
    libc_base_commit = libc_git("rev-parse", "HEAD")
    agc_source = libc_repo / "core/libs/prx/libSceAgcDriver/Execution/src/DriverMemory.cpp"
    agc_source.parent.mkdir(parents=True)
    agc_source.write_text("compatible AGC relocation change\n", encoding="utf-8")
    libc_git("add", ".")
    libc_git("commit", "-qm", "first targeted AGC relocation")
    libc_agc_previous_commit = libc_git("rev-parse", "HEAD")
    agc_source.write_text("follow-up targeted AGC relocation\n", encoding="utf-8")
    libc_git("add", ".")
    libc_git("commit", "-qm", "follow-up AGC relocation")
    libc_agc_commit = libc_git("rev-parse", "HEAD")
    libc_source.write_text("guest locale callback bridges\n", encoding="utf-8")
    libc_git("add", ".")
    libc_git("commit", "-qm", "targeted guest locale bridge")
    libc_target_commit = libc_git("rev-parse", "HEAD")
    libc_baseline_prx = fixture(install="@rpath/libc.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease"))
    libc_target_symbols = tuple(sorted(("_sceLocaleRetain", "_sceLocaleRelease", *LIBC_ADDITIVE_EXPORTS)))
    libc_target_prx = fixture(install="@rpath/libc.prx", symbols=libc_target_symbols)
    agc_unchanged = fixture(install="@rpath/libSceAgcDriver.prx", symbol="_sceAgcCreateShader")
    agc_previous = fixture(install="@rpath/libSceAgcDriver.prx", symbols=("_sceAgcCreateShader", "_previous"))
    auxiliary_prx = fixture(install="@rpath/libSceUserService.prx", symbol="_sceUserServiceInit")
    libc_baseline_entries = []
    agc_exports = inspect(agc_unchanged)[0]["exports"]
    for name, binary, exports in (("libc.prx", libc_baseline_prx, None), ("libSceAgcDriver.prx", agc_unchanged, agc_exports), ("libSceUserService.prx", auxiliary_prx, None)):
        inspected = inspect(binary)[0]
        inspected["architecture"] = [inspected["architecture"]]
        libc_baseline_entries.append({"name": name, "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **inspected, "exports": exports})
    libc_build = libc_repo / "build-ios-libc-targeted/core/libs/libs"
    libc_build.mkdir(parents=True)
    (libc_build / "libc.prx").write_bytes(libc_target_prx)
    libc_target_manifest_path = work / "libc-target-manifest.json"
    libc_environment = dict(environment, IOS_SDK_PATH=target_manifest["target"]["sdk_path"], IOS_SDK_VERSION="26.6", IOS_DEPLOYMENT_TARGET="18.0", IOS_TARGET_ARCH="arm64", IOS_TARGET_TRIPLE="arm64-apple-ios18.0")
    libc_manifest_result = subprocess.run([sys.executable, str(libc_tools / "write-ios-library-manifest.py"), "--mode", "libc", "--build", "build-ios-libc-targeted", "--output", str(libc_target_manifest_path)], cwd=libc_repo, env=libc_environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if libc_manifest_result.returncode != 0:
        sys.exit(f"targeted libc manifest writer fixture failed: {libc_manifest_result.stdout}\n{libc_manifest_result.stderr}")
    libc_target_manifest = json.loads(libc_target_manifest_path.read_text(encoding="utf-8"))
    if libc_target_manifest["source_commit"] != libc_target_commit or libc_target_manifest["build_mode"] != "libc" or libc_target_manifest["libraries"][0]["exports"] != sorted(libc_target_symbols) or set(libc_target_symbols) - {"_sceLocaleRetain", "_sceLocaleRelease"} != LIBC_ADDITIVE_EXPORTS:
        sys.exit("targeted libc manifest writer recorded incorrect provenance, build mode or exports")
    libc_full_manifest = {"schema": 1, "build_mode": "repacked", "source_commit": libc_base_commit, "source_revision_provenance": "fixture source revision", "submodules": [], "target": target_manifest["target"], "libraries": libc_baseline_entries, "replacements": [{"name": "libSceAgcDriver.prx", "source_commit": libc_agc_previous_commit, "sha256": hashlib.sha256(agc_previous).hexdigest()}, {"name": "libSceAgcDriver.prx", "source_commit": libc_agc_commit, "sha256": hashlib.sha256(agc_unchanged).hexdigest()}]}
    libc_app = "Payload/Dreaming.app"
    libc_manifest_path = f"{libc_app}/RecompileXBuildManifest.json"
    libc_original_members = {
        f"{libc_app}/RxPlayer": b"player",
        f"{libc_app}/Frameworks/Game.dylib": b"game",
        f"{libc_app}/Frameworks/libc.prx": libc_baseline_prx,
        f"{libc_app}/Frameworks/libSceAgcDriver.prx": agc_unchanged,
        f"{libc_app}/Frameworks/libSceUserService.prx": auxiliary_prx,
        f"{libc_app}/Frameworks/librx_runtime.dylib": b"runtime",
        f"{libc_app}/Frameworks/libMoltenVK.dylib": b"moltenvk",
        libc_manifest_path: json.dumps(libc_full_manifest).encode(),
    }
    libc_ipa = work / "Dreaming-libc.ipa"
    with zipfile.ZipFile(libc_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in libc_original_members.items():
            archive.writestr(name, content)
    libc_replacement_path = work / "libc.prx"
    libc_replacement_path.write_bytes(libc_target_prx)
    libc_baseline_path = work / "Dreaming-libc-baseline.json"
    libc_baseline_result = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(libc_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(libc_baseline_path), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if libc_baseline_result.returncode != 0:
        sys.exit(f"targeted libc baseline fixture failed: {libc_baseline_result.stdout}\n{libc_baseline_result.stderr}")
    libc_baseline = json.loads(libc_baseline_path.read_text(encoding="utf-8"))
    libc_baseline_by_name = {entry["name"]: entry for entry in libc_baseline["libraries"]}
    if libc_baseline_by_name["libSceAgcDriver.prx"]["exports"] != agc_exports or libc_baseline["replacements"] != libc_full_manifest["replacements"]:
        sys.exit("targeted libc baseline did not preserve validated AGC exports and replacement history")
    for label in ("exports", "hash", "dependencies", "source", "history_hash"):
        altered_manifest = json.loads(json.dumps(libc_full_manifest))
        agc_entry = next(entry for entry in altered_manifest["libraries"] if entry["name"] == "libSceAgcDriver.prx")
        if label == "exports":
            agc_entry["exports"] = ["_unrecordedAgcExport"]
        elif label == "hash":
            agc_entry["sha256"] = "0" * 64
        elif label == "dependencies":
            agc_entry["dependencies"] = ["@rpath/unexpected.prx"]
        elif label == "source":
            altered_manifest["source_commit"] = libc_agc_commit
        else:
            altered_manifest["replacements"][-1]["sha256"] = "0" * 64
        altered_ipa = work / f"Dreaming-libc-altered-{label}.ipa"
        with zipfile.ZipFile(altered_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
            for member_name, content in libc_original_members.items():
                archive.writestr(member_name, json.dumps(altered_manifest).encode() if member_name == libc_manifest_path else content)
        altered_baseline = work / f"Dreaming-libc-altered-{label}.json"
        altered_result = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(altered_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(altered_baseline), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if altered_result.returncode == 0 or altered_baseline.exists():
            sys.exit(f"targeted libc baseline accepted altered AGC {label} provenance")
    libc_output = work / "Dreaming-libc-repacked.ipa"
    altered_external_baseline = json.loads(json.dumps(libc_baseline))
    altered_external_agc = next(entry for entry in altered_external_baseline["libraries"] if entry["name"] == "libSceAgcDriver.prx")
    altered_external_agc["exports"] = ["_externalBaselineMismatch"]
    altered_external_path = work / "Dreaming-libc-altered-external-baseline.json"
    altered_external_path.write_text(json.dumps(altered_external_baseline), encoding="utf-8")
    altered_external_output = work / "Dreaming-libc-altered-external-baseline.ipa"
    altered_external_result = subprocess.run([sys.executable, str(script), "--ipa", str(libc_ipa), "--base-manifest", str(altered_external_path), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(altered_external_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if altered_external_result.returncode == 0 or altered_external_output.exists() or "external baseline manifest differs" not in altered_external_result.stderr:
        sys.exit("libc replacement accepted external baseline exports that differ from the embedded AGC manifest")
    libc_result = subprocess.run([sys.executable, str(script), "--ipa", str(libc_ipa), "--base-manifest", str(libc_baseline_path), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(libc_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if libc_result.returncode != 0:
        sys.exit(f"targeted libc replacement fixture failed: {libc_result.stdout}\n{libc_result.stderr}")
    empty_members = {name: content for name, content in libc_original_members.items() if not name.endswith("/Frameworks/Game.dylib")}
    empty_ipa = work / "RxPlayer-empty-libc.ipa"
    with zipfile.ZipFile(empty_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in empty_members.items():
            archive.writestr(name, content)
    empty_baseline = work / "RxPlayer-empty-libc-baseline.json"
    empty_baseline_result = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(empty_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(empty_baseline), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if empty_baseline_result.returncode != 0:
        sys.exit(f"targeted libc baseline refused a player base without a game: {empty_baseline_result.stdout}\n{empty_baseline_result.stderr}")
    empty_output = work / "RxPlayer-empty-libc-repacked.ipa"
    empty_result = subprocess.run([sys.executable, str(script), "--ipa", str(empty_ipa), "--base-manifest", str(empty_baseline), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(empty_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if empty_result.returncode != 0:
        sys.exit(f"targeted libc replacement refused a player base without a game: {empty_result.stdout}\n{empty_result.stderr}")
    with zipfile.ZipFile(empty_output) as archive:
        if any(name.endswith("/Frameworks/Game.dylib") for name in archive.namelist()) or archive.read(f"{libc_app}/Frameworks/libc.prx") != libc_target_prx:
            sys.exit("targeted libc replacement of a player base added a game or kept the old libc")
    double_ipa = work / "RxPlayer-two-games.ipa"
    with zipfile.ZipFile(double_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in libc_original_members.items():
            archive.writestr(name, content)
        archive.writestr("Payload/Other.app/Frameworks/Game.dylib", b"game")
    double_output = work / "RxPlayer-two-games-repacked.ipa"
    double_result = subprocess.run([sys.executable, str(script), "--ipa", str(double_ipa), "--base-manifest", str(libc_baseline_path), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(double_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if double_result.returncode == 0 or double_output.exists() or "at most one Frameworks/Game.dylib" not in double_result.stderr:
        sys.exit("targeted libc replacement accepted an IPA with two Game.dylib files")
    with zipfile.ZipFile(libc_output) as archive:
        if archive.testzip() is not None:
            sys.exit("targeted libc fixture ZIP failed integrity validation")
        for name, content in libc_original_members.items():
            expected = libc_target_prx if name.endswith("/Frameworks/libc.prx") else content
            if name == libc_manifest_path:
                continue
            if archive.read(name) != expected:
                sys.exit(f"targeted libc replacement changed an unexpected member: {name}")
        libc_updated_manifest = json.loads(archive.read(libc_manifest_path))
        if libc_updated_manifest["libraries"][0]["sha256"] != hashlib.sha256(libc_target_prx).hexdigest() or libc_updated_manifest["libraries"][0]["exports"] != libc_target_manifest["libraries"][0]["exports"] or libc_updated_manifest["replacements"][-1]["name"] != "libc.prx":
            sys.exit("targeted libc replacement provenance was not updated")
        libc_updated_by_name = {entry["name"]: entry for entry in libc_updated_manifest["libraries"]}
        if libc_updated_by_name["libSceAgcDriver.prx"]["exports"] != agc_exports or libc_updated_manifest["replacements"][:-1] != libc_full_manifest["replacements"]:
            sys.exit("targeted libc replacement changed prior AGC export metadata or replacement history")
    recovery_previous_exports = [f"_recoverybase{index:05d}" for index in range(7287)]
    recovery_actual_exports = sorted((*recovery_previous_exports, *relocation_exports))
    recovery_agc_prx = fixture(install="@rpath/libSceAgcDriver.prx", symbols=recovery_actual_exports)
    recovery_agc_hash = hashlib.sha256(recovery_agc_prx).hexdigest()
    if len(recovery_previous_exports) != 7287 or len(inspect(recovery_agc_prx)[0]["exports"]) != 7289:
        sys.exit("stale AGC export recovery fixture does not reproduce the reported 7,287-to-7,289 export counts")
    recovery_tools = work / "recovery-tools"
    recovery_tools.mkdir()
    for tool_name in ("create-ipa-library-baseline.py", "replace-ios-library-in-ipa.py", "macho_inspect.py", "submodule_status.py", "ipa_compatibility.py"):
        (recovery_tools / tool_name).write_bytes((root / "tools/ios" / tool_name).read_bytes())
    recovery_policy_path = recovery_tools / "ipa_compatibility.py"
    recovery_policy = recovery_policy_path.read_text(encoding="utf-8")
    recovery_policy = recovery_policy.replace("bda2c7177fa13a87567d07a35fe24daac853fe3e0c1f3ac77740278d301fc454", recovery_agc_hash)
    recovery_policy_path.write_text(recovery_policy, encoding="utf-8")
    recovery_full_manifest = json.loads(json.dumps(libc_full_manifest))
    recovery_agc_entry = next(entry for entry in recovery_full_manifest["libraries"] if entry["name"] == "libSceAgcDriver.prx")
    recovery_agc_entry.update({"sha256": recovery_agc_hash, "size": len(recovery_agc_prx), "exports": recovery_previous_exports})
    recovery_full_manifest["replacements"][-1]["sha256"] = recovery_agc_hash
    recovery_ipa_members = dict(libc_original_members)
    recovery_ipa_members[f"{libc_app}/Frameworks/libSceAgcDriver.prx"] = recovery_agc_prx
    recovery_ipa_members[libc_manifest_path] = json.dumps(recovery_full_manifest).encode()
    recovery_ipa = work / "Dreaming-libc-stale-agc-exports.ipa"
    with zipfile.ZipFile(recovery_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in recovery_ipa_members.items():
            archive.writestr(name, content)
    recovery_baseline_path = work / "Dreaming-libc-recovered-baseline.json"
    recovery_baseline_result = subprocess.run([sys.executable, str(recovery_tools / "create-ipa-library-baseline.py"), "--ipa", str(recovery_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(recovery_baseline_path), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if recovery_baseline_result.returncode != 0:
        sys.exit(f"stale AGC export baseline recovery failed: {recovery_baseline_result.stdout}\n{recovery_baseline_result.stderr}")
    recovery_baseline = json.loads(recovery_baseline_path.read_text(encoding="utf-8"))
    recovery_agc_record = {
        "added_exports": sorted(relocation_exports),
        "library": "libSceAgcDriver.prx",
        "previous_export_count": 7287,
        "previous_exports_sha256": hashlib.sha256(json.dumps(recovery_previous_exports, separators=(",", ":")).encode()).hexdigest(),
        "sha256": recovery_agc_hash,
        "source_commit": libc_agc_commit,
    }
    recovery_baseline_agc = next(entry for entry in recovery_baseline["libraries"] if entry["name"] == "libSceAgcDriver.prx")
    if recovery_baseline_agc["exports"] != recovery_actual_exports or recovery_baseline.get("export_recoveries") != [recovery_agc_record]:
        sys.exit("baseline recovery did not replace only the verified stale AGC export metadata")
    missing_baseline_output = work / "Dreaming-libc-missing-recovery-baseline.ipa"
    missing_baseline_result = subprocess.run([sys.executable, str(recovery_tools / "replace-ios-library-in-ipa.py"), "--ipa", str(recovery_ipa), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(missing_baseline_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if missing_baseline_result.returncode == 0 or missing_baseline_output.exists() or "generate a verified baseline" not in missing_baseline_result.stderr:
        sys.exit("replacement proceeded without the required verified stale-export baseline")
    recovery_output = work / "Dreaming-libc-recovered.ipa"
    recovery_repack_result = subprocess.run([sys.executable, str(recovery_tools / "replace-ios-library-in-ipa.py"), "--ipa", str(recovery_ipa), "--base-manifest", str(recovery_baseline_path), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(recovery_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if recovery_repack_result.returncode != 0:
        sys.exit(f"sequential AGC recovery and libc replacement failed: {recovery_repack_result.stdout}\n{recovery_repack_result.stderr}")
    with zipfile.ZipFile(recovery_output) as archive:
        if archive.testzip() is not None:
            sys.exit("recovered AGC and libc replacement fixture ZIP failed integrity validation")
        for name, content in recovery_ipa_members.items():
            expected = libc_target_prx if name.endswith("/Frameworks/libc.prx") else content
            if name == libc_manifest_path:
                continue
            if archive.read(name) != expected:
                sys.exit(f"sequential AGC recovery and libc replacement changed an unexpected member: {name}")
        recovery_repacked_manifest = json.loads(archive.read(libc_manifest_path))
        recovery_repacked_entries = {entry["name"]: entry for entry in recovery_repacked_manifest["libraries"]}
        if recovery_repacked_entries["libSceAgcDriver.prx"]["exports"] != recovery_actual_exports or recovery_repacked_manifest.get("export_recoveries") != [recovery_agc_record]:
            sys.exit("libc replacement did not carry the verified complete AGC export set and recovery record")
    recovery_repeat_baseline = work / "Dreaming-libc-recovered-repeat-baseline.json"
    recovery_repeat_result = subprocess.run([sys.executable, str(recovery_tools / "create-ipa-library-baseline.py"), "--ipa", str(recovery_output), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(recovery_repeat_baseline), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if recovery_repeat_result.returncode != 0:
        sys.exit(f"subsequent baseline rejected the corrected AGC exports: {recovery_repeat_result.stdout}\n{recovery_repeat_result.stderr}")
    libc_source.write_text("later compatible libc source revision\n", encoding="utf-8")
    libc_git("add", ".")
    libc_git("commit", "-qm", "future compatible targeted source")
    future_agc_commit = libc_git("rev-parse", "HEAD")
    future_agc_prx = recovery_agc_prx + b"\0future-compatible-build"
    future_agc_hash = hashlib.sha256(future_agc_prx).hexdigest()
    future_manifest = json.loads(json.dumps(recovery_repacked_manifest))
    future_agc_entry = next(entry for entry in future_manifest["libraries"] if entry["name"] == "libSceAgcDriver.prx")
    future_agc_entry.update({"sha256": future_agc_hash, "size": len(future_agc_prx), "exports": recovery_actual_exports})
    future_manifest["replacements"].append({"name": "libSceAgcDriver.prx", "source_commit": future_agc_commit, "sha256": future_agc_hash})
    with zipfile.ZipFile(recovery_output) as archive:
        future_members = {item.filename: archive.read(item) for item in archive.infolist()}
    future_members[f"{libc_app}/Frameworks/libSceAgcDriver.prx"] = future_agc_prx
    future_members[libc_manifest_path] = json.dumps(future_manifest).encode()
    future_ipa = work / "Dreaming-libc-recovered-future-agc-hash.ipa"
    with zipfile.ZipFile(future_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in future_members.items():
            archive.writestr(name, content)
    future_target_manifest = json.loads(json.dumps(libc_target_manifest))
    future_target_manifest["source_commit"] = future_agc_commit
    future_target_manifest_path = work / "libc-future-target-manifest.json"
    future_target_manifest_path.write_text(json.dumps(future_target_manifest), encoding="utf-8")
    future_baseline_path = work / "Dreaming-libc-future-agc-baseline.json"
    future_baseline_result = subprocess.run([sys.executable, str(recovery_tools / "create-ipa-library-baseline.py"), "--ipa", str(future_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(future_target_manifest_path), "--library", "libc", "--output", str(future_baseline_path), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if future_baseline_result.returncode != 0:
        sys.exit(f"historical AGC recovery rejected a later AGC binary hash: {future_baseline_result.stdout}\n{future_baseline_result.stderr}")
    future_baseline = json.loads(future_baseline_path.read_text(encoding="utf-8"))
    if future_baseline.get("export_recoveries") != [recovery_agc_record] or next(entry for entry in future_baseline["libraries"] if entry["name"] == "libSceAgcDriver.prx")["sha256"] != future_agc_hash:
        sys.exit("future AGC baseline did not preserve the historical recovery record and current binary hash")
    future_output = work / "Dreaming-libc-future-agc-recovered.ipa"
    future_repack_result = subprocess.run([sys.executable, str(recovery_tools / "replace-ios-library-in-ipa.py"), "--ipa", str(future_ipa), "--base-manifest", str(future_baseline_path), "--target-manifest", str(future_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(future_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if future_repack_result.returncode != 0:
        sys.exit(f"sequential libc replacement rejected the later AGC hash: {future_repack_result.stdout}\n{future_repack_result.stderr}")
    with zipfile.ZipFile(future_output) as archive:
        future_repacked = json.loads(archive.read(libc_manifest_path))
        future_repacked_entries = {entry["name"]: entry for entry in future_repacked["libraries"]}
        if archive.read(f"{libc_app}/Frameworks/libSceAgcDriver.prx") != future_agc_prx or future_repacked.get("export_recoveries") != [recovery_agc_record] or future_repacked_entries["libSceAgcDriver.prx"]["sha256"] != future_agc_hash:
            sys.exit("sequential replacement changed the future AGC binary or historical recovery record")
    recovery_rejections = (
        ("unknown-addition", fixture(install="@rpath/libSceAgcDriver.prx", symbols=(*recovery_previous_exports, *relocation_exports, "_unreviewed"))),
        ("missing-export", fixture(install="@rpath/libSceAgcDriver.prx", symbols=(*recovery_previous_exports[:-1], *relocation_exports))),
    )
    for label, altered_agc in recovery_rejections:
        altered_hash = hashlib.sha256(altered_agc).hexdigest()
        altered_manifest = json.loads(json.dumps(recovery_full_manifest))
        altered_agc_entry = next(entry for entry in altered_manifest["libraries"] if entry["name"] == "libSceAgcDriver.prx")
        altered_agc_entry.update({"sha256": altered_hash, "size": len(altered_agc)})
        altered_manifest["replacements"][-1]["sha256"] = altered_hash
        altered_members = dict(recovery_ipa_members)
        altered_members[f"{libc_app}/Frameworks/libSceAgcDriver.prx"] = altered_agc
        altered_members[libc_manifest_path] = json.dumps(altered_manifest).encode()
        altered_ipa = work / f"Dreaming-libc-recovery-{label}.ipa"
        with zipfile.ZipFile(altered_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
            for name, content in altered_members.items():
                archive.writestr(name, content)
        altered_baseline_path = work / f"Dreaming-libc-recovery-{label}.json"
        altered_result = subprocess.run([sys.executable, str(recovery_tools / "create-ipa-library-baseline.py"), "--ipa", str(altered_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(altered_baseline_path), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if altered_result.returncode == 0 or altered_baseline_path.exists():
            sys.exit(f"historical AGC export recovery accepted {label}")
    for label in ("entry-hash", "history-hash", "provenance", "dependency"):
        altered_manifest = json.loads(json.dumps(recovery_full_manifest))
        altered_agc_entry = next(entry for entry in altered_manifest["libraries"] if entry["name"] == "libSceAgcDriver.prx")
        if label == "entry-hash":
            altered_agc_entry["sha256"] = "0" * 64
        elif label == "history-hash":
            altered_manifest["replacements"][-1]["sha256"] = "0" * 64
        elif label == "provenance":
            altered_manifest["replacements"][-1]["source_commit"] = "0" * 40
        else:
            altered_agc_entry["dependencies"] = ["@rpath/unexpected.prx"]
        altered_ipa = work / f"Dreaming-libc-recovery-invalid-{label}.ipa"
        with zipfile.ZipFile(altered_ipa, "w", zipfile.ZIP_DEFLATED) as archive:
            for name, content in recovery_ipa_members.items():
                archive.writestr(name, json.dumps(altered_manifest).encode() if name == libc_manifest_path else content)
        altered_baseline_path = work / f"Dreaming-libc-recovery-invalid-{label}.json"
        altered_result = subprocess.run([sys.executable, str(recovery_tools / "create-ipa-library-baseline.py"), "--ipa", str(altered_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--output", str(altered_baseline_path), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if altered_result.returncode == 0 or altered_baseline_path.exists():
            sys.exit(f"historical AGC export recovery accepted altered {label}")
    altered_recovery_external = json.loads(json.dumps(recovery_baseline))
    altered_recovery_external["source_revision_provenance"] = "altered provenance"
    altered_recovery_path = work / "Dreaming-libc-recovery-altered-external.json"
    altered_recovery_path.write_text(json.dumps(altered_recovery_external), encoding="utf-8")
    altered_recovery_output = work / "Dreaming-libc-recovery-altered-external.ipa"
    altered_recovery_result = subprocess.run([sys.executable, str(recovery_tools / "replace-ios-library-in-ipa.py"), "--ipa", str(recovery_ipa), "--base-manifest", str(altered_recovery_path), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(altered_recovery_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if altered_recovery_result.returncode == 0 or altered_recovery_output.exists() or "external baseline manifest differs" not in altered_recovery_result.stderr:
        sys.exit("sequential replacement accepted an unrelated external provenance alteration")
    altered_recovery_exports = json.loads(json.dumps(recovery_baseline))
    altered_recovery_exports["export_recoveries"][0]["added_exports"] = ["_unapproved"]
    altered_recovery_exports_path = work / "Dreaming-libc-recovery-altered-exports.json"
    altered_recovery_exports_path.write_text(json.dumps(altered_recovery_exports), encoding="utf-8")
    altered_recovery_exports_output = work / "Dreaming-libc-recovery-altered-exports.ipa"
    altered_recovery_exports_result = subprocess.run([sys.executable, str(recovery_tools / "replace-ios-library-in-ipa.py"), "--ipa", str(recovery_ipa), "--base-manifest", str(altered_recovery_exports_path), "--target-manifest", str(libc_target_manifest_path), "--library", "libc", "--replacement", str(libc_replacement_path), "--output", str(altered_recovery_exports_output), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if altered_recovery_exports_result.returncode == 0 or altered_recovery_exports_output.exists() or "external baseline manifest differs" not in altered_recovery_exports_result.stderr:
        sys.exit("sequential replacement accepted altered authorized-export recovery metadata")
    incompatible_libc_exports = (
        ("removed", fixture(install="@rpath/libc.prx", symbols=("_sceLocaleRetain",)), "removes or renames libc exports"),
        ("added", fixture(install="@rpath/libc.prx", symbols=(*libc_target_symbols, "_unreviewed")), "adds libc exports"),
    )
    for label, binary, message in incompatible_libc_exports:
        variant_path = work / f"libc-{label}.prx"
        variant_path.write_bytes(binary)
        observed = inspect(binary)[0]
        observed["architecture"] = [observed["architecture"]]
        entry = {"name": "libc.prx", "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **observed}
        manifest = dict(libc_target_manifest, libraries=[entry])
        manifest_path_variant = work / f"libc-{label}-manifest.json"
        manifest_path_variant.write_text(json.dumps(manifest), encoding="utf-8")
        output_variant = work / f"libc-{label}.ipa"
        result_variant = subprocess.run([sys.executable, str(script), "--ipa", str(libc_ipa), "--target-manifest", str(manifest_path_variant), "--library", "libc", "--replacement", str(variant_path), "--output", str(output_variant), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if result_variant.returncode == 0 or output_variant.exists() or message not in result_variant.stderr:
            sys.exit(f"incompatible libc {label} export set was not rejected: {result_variant.stdout}\n{result_variant.stderr}")
    incompatible_libc_metadata = (
        ("architecture", fixture(cpu=0x01000007, install="@rpath/libc.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease")), "single-architecture arm64"),
        ("platform", fixture(platform=1, install="@rpath/libc.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease")), "iPhoneOS"),
        ("minimum_os", fixture(minimum=17 << 16, install="@rpath/libc.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease")), "minimum_os"),
        ("sdk_version", fixture(sdk=(26 << 16) | (7 << 8), install="@rpath/libc.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease")), "sdk_version"),
        ("install_name", fixture(install="@rpath/incompatible.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease")), "install_name"),
        ("dependencies", fixture(dependency="@rpath/other.prx", install="@rpath/libc.prx", symbols=("_sceLocaleRetain", "_sceLocaleRelease")), "dependencies"),
    )
    for label, binary, message in incompatible_libc_metadata:
        variant_path = work / f"libc-metadata-{label}.prx"
        variant_path.write_bytes(binary)
        observed = inspect(binary)[0]
        observed["architecture"] = [observed["architecture"]]
        entry = {"name": "libc.prx", "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **observed}
        manifest = dict(libc_target_manifest, libraries=[entry])
        manifest_path_variant = work / f"libc-metadata-{label}-manifest.json"
        manifest_path_variant.write_text(json.dumps(manifest), encoding="utf-8")
        output_variant = work / f"libc-metadata-{label}.ipa"
        result_variant = subprocess.run([sys.executable, str(script), "--ipa", str(libc_ipa), "--target-manifest", str(manifest_path_variant), "--library", "libc", "--replacement", str(variant_path), "--output", str(output_variant), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if result_variant.returncode == 0 or output_variant.exists() or message not in result_variant.stderr:
            sys.exit(f"incompatible libc {label} metadata was not rejected: {result_variant.stdout}\n{result_variant.stderr}")
    libc_unrelated = libc_repo / "core/libs/prx/libSceKernel/System/Unrelated.cpp"
    libc_unrelated.parent.mkdir(parents=True)
    libc_unrelated.write_text("unrelated system library change\n", encoding="utf-8")
    libc_git("add", ".")
    libc_git("commit", "-qm", "unrelated native library change")
    libc_bad_source_manifest = dict(libc_target_manifest, source_commit=libc_git("rev-parse", "HEAD"))
    libc_bad_source_path = work / "libc-unrelated-source-manifest.json"
    libc_bad_source_path.write_text(json.dumps(libc_bad_source_manifest), encoding="utf-8")
    libc_bad_baseline = work / "libc-unrelated-baseline.json"
    libc_bad_source = subprocess.run([sys.executable, str(baseline_script), "--ipa", str(libc_ipa), "--source-commit", libc_base_commit, "--target-manifest", str(libc_bad_source_path), "--library", "libc", "--output", str(libc_bad_baseline), "--repository", str(libc_repo)], env=environment, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if libc_bad_source.returncode == 0 or libc_bad_baseline.exists() or "outside the libc" not in libc_bad_source.stderr:
        sys.exit("targeted libc baseline accepted an unrelated native library source change")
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
print("IPA replacement fixtures passed: AGC additive-export compatibility, actual 7,287-to-7,289 export recovery, historical recovery retention across a later AGC hash, sequential libc replacement, the exact five reviewed libc additions, unknown/removal rejection, recovery hash/provenance rejection, libc metadata rejection, unrelated-source rejection, ZIP integrity and unchanged game/player/runtime/library members")
