import argparse
import re
import shlex
import sys
from pathlib import Path


FRAMEWORK_HEADERS = {
    "UIKit/UIKit.h": "UIKit",
    "CoreGraphics/CoreGraphics.h": "CoreGraphics",
    "UniformTypeIdentifiers/UniformTypeIdentifiers.h": "UniformTypeIdentifiers",
}
FRAMEWORK_SYMBOLS = {
    "CGRectGetMidX": "CoreGraphics",
    "CGRectGetMidY": "CoreGraphics",
}
FRAMEWORKS = {"UIKit", "Foundation", "CoreGraphics", "UniformTypeIdentifiers"}
KNOWN_BUILD_DIAGNOSTICS = (
    (re.compile(r"property\s+['`‘’]?data['`‘’]?\s+not found on object of type\s+['`‘’]?UTType", re.I), "Objective-C UTType.data API mismatch"),
    (re.compile(r"use of undeclared identifier\s+['`‘’]?sender", re.I), "out-of-scope sender captured by asynchronous UI code"),
    (re.compile(r"Undefined symbols for architecture\s+arm64[\s\S]{0,1200}_CGRectGetMidX"), "missing CoreGraphics CGRectGetMidX link dependency"),
    (re.compile(r"Undefined symbols for architecture\s+arm64[\s\S]{0,1200}_CGRectGetMidY"), "missing CoreGraphics CGRectGetMidY link dependency"),
    (re.compile(r"ignoring duplicate libraries:\s*['`]?(-lobjc)['`]?", re.I), "duplicate Objective-C runtime linkage"),
    (re.compile(r"\*\* BUILD FAILED \*\*"), "Xcode build failed; inspect the captured log for the first compiler or linker error"),
)


def cmake_commands(source, name):
    pattern = re.compile(r"\b" + re.escape(name) + r"\s*\(", re.I)
    commands = []
    for match in pattern.finditer(source):
        cursor = match.end()
        start = cursor
        depth = 1
        quoted = False
        escaped = False
        while cursor < len(source) and depth:
            character = source[cursor]
            if escaped:
                escaped = False
            elif character == "\\" and quoted:
                escaped = True
            elif character == '"':
                quoted = not quoted
            elif not quoted and character == "(":
                depth += 1
            elif not quoted and character == ")":
                depth -= 1
            cursor += 1
        if depth:
            raise ValueError(f"unterminated CMake {name} command")
        commands.append(shlex.split(source[start:cursor - 1], posix=True))
    return commands


def linked_libraries(source, target):
    libraries = []
    for arguments in cmake_commands(source, "target_link_libraries"):
        if arguments and arguments[0] == target:
            libraries.extend(arguments[1:])
    return libraries


def linked_frameworks(libraries):
    frameworks = set()
    index = 0
    while index < len(libraries):
        item = libraries[index]
        if item == "-framework" and index + 1 < len(libraries):
            frameworks.add(libraries[index + 1])
            index += 2
            continue
        if item.startswith("-framework "):
            frameworks.add(item.split(None, 1)[1])
        index += 1
    return frameworks


def audit_project(root):
    root = Path(root)
    cmake_path = root / "tools/ios/probe/CMakeLists.txt"
    source_path = root / "tools/ios/probe/Main.mm"
    probe_path = root / "tools/ios/probe/Probe.cpp"
    archive_path = root / "tools/ios/probe/IpaArchive.cpp"
    build_path = root / "tools/ios/build-rx-probe.sh"
    package_path = root / "tools/ios/package-unsigned-ipa.sh"
    host_tests_path = root / "tools/ios/probe/test-host.sh"
    artifact_validator_path = root / "tools/ios/probe/verify_artifacts.py"
    github_workflow_path = root / ".github/workflows/rx-probe.yml"
    codemagic_path = root / "codemagic.yaml"
    errors = []
    required_paths = (cmake_path, source_path, probe_path, archive_path, build_path, package_path,
                      host_tests_path, artifact_validator_path, github_workflow_path, codemagic_path)
    missing = [str(path.relative_to(root)) for path in required_paths if not path.is_file()]
    if missing:
        return ["required RxProbe build source is missing: " + ", ".join(missing)]

    cmake = cmake_path.read_text()
    main = source_path.read_text()
    build = build_path.read_text()
    package = package_path.read_text()
    github_workflow = github_workflow_path.read_text()
    codemagic = codemagic_path.read_text()
    app_libraries = linked_libraries(cmake, "RxProbe")
    image_libraries = linked_libraries(cmake, "probe_image")
    frameworks = linked_frameworks(app_libraries)
    required_frameworks = {"Foundation"}
    for header, framework in FRAMEWORK_HEADERS.items():
        if f"#import <{header}>" in main:
            required_frameworks.add(framework)
    for symbol, framework in FRAMEWORK_SYMBOLS.items():
        if re.search(r"\b" + re.escape(symbol) + r"\s*\(", main):
            required_frameworks.add(framework)
    for framework in sorted(required_frameworks - frameworks):
        errors.append(f"RxProbe target uses {framework} APIs but does not link -framework {framework}")

    if not re.search(r"\bproject\s*\(\s*RxProbe\s+LANGUAGES\s+CXX\s*\)", cmake):
        errors.append("RxProbe CMake project must enable C++ before configuring Apple Objective-C++")
    if not re.search(r"\benable_language\s*\(\s*OBJCXX\s*\)", cmake):
        errors.append("iOS CMake target does not enable Objective-C++")
    if not re.search(r"\badd_executable\s*\(\s*RxProbe\s+MACOSX_BUNDLE\s+Main\.mm\s*\)", cmake):
        errors.append("RxProbe app target is not built from Main.mm as an application bundle")
    if "probe_image" not in app_libraries:
        errors.append("RxProbe app does not link the native probe_image library")
    if "z" not in image_libraries:
        errors.append("probe_image does not link the system zlib dependency")
    if "XCODE_EMBED_FRAMEWORKS RxReference" not in cmake or "XCODE_EMBED_FRAMEWORKS_CODE_SIGN_ON_COPY YES" not in cmake:
        errors.append("RxReference is not configured to be embedded in the RxProbe app")
    if "XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES" not in cmake:
        errors.append("RxProbe Objective-C++ ARC setting is missing")
    if "XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME NO" not in cmake:
        errors.append("Xcode is not configured to avoid duplicate Objective-C runtime autolinking")
    if 'XCODE_ATTRIBUTE_LD_RUNPATH_SEARCH_PATHS "@executable_path/Frameworks"' not in cmake:
        errors.append("RxProbe app does not explicitly configure the embedded framework runtime search path")
    if any(item == "-lobjc" for item in app_libraries):
        errors.append("RxProbe manually links -lobjc in addition to the configured Xcode runtime")
    if not re.search(r"\bOBJCXX_STANDARD\s+20\b", cmake):
        errors.append("RxProbe Objective-C++ target does not request C++20")
    if "UTType.data" in main:
        errors.append("Main.mm uses the Swift-style UTType.data spelling instead of Objective-C UTTypeData")
    if "UTTypeData" not in main:
        errors.append("Main.mm does not use the Objective-C UTTypeData constant")
    if not re.search(r"IOS_TARGET_ARCH:-arm64", build) or not re.search(r"IOS_DEPLOYMENT_TARGET:-18\.0", build):
        errors.append("RxProbe build defaults do not target ARM64 and iOS 18.0")
    if 'bash "$script_dir/probe/test-host.sh"' not in build:
        errors.append("RxProbe build does not run the portable regression and strict-warning preflight")
    if ("probe/verify_artifacts.py" not in build or "--source-revision" not in build or
            "--xcode-build" not in build or "--sdk-version" not in build):
        errors.append("RxProbe build does not validate IPA, ZIP, binary and toolchain provenance")
    if '"${ipa_path%.ipa}-manifest.json"' not in build:
        errors.append("RxProbe build does not produce the validated unsigned artifact manifest")
    if "RxProbe-unsigned-manifest.json" not in github_workflow:
        errors.append("GitHub RxProbe workflow does not upload its verified artifact manifest")
    if "RxProbe-unsigned-manifest.json" not in codemagic:
        errors.append("Codemagic RxProbe workflow does not expose its verified artifact manifest")
    for script_name in ("build-rx-probe.sh", "package-unsigned-ipa.sh", "probe/test-host.sh"):
        if script_name not in build:
            errors.append(f"RxProbe build does not syntax-check {script_name}")
    if "CODE_SIGNING_ALLOWED=NO" not in build or "CODE_SIGNING_REQUIRED=NO" not in build:
        errors.append("RxProbe build does not explicitly disable signing")
    if "test ! -e \"$app/_CodeSignature\"" not in build or "test ! -e \"$app/embedded.mobileprovision\"" not in build:
        errors.append("RxProbe post-build checks do not reject signed or provisioned app bundles")
    if "unzip -t \"$ipa_path\"" not in build or "package-unsigned-ipa.sh\" \"$ipa_path\"" not in build:
        errors.append("RxProbe IPA validation or LiveContainer ZIP packaging stage is missing")
    if "unzip -tq \"$zip_path\"" not in package or "cmp \"$ipa_path\" -" not in package:
        errors.append("LiveContainer ZIP validation does not verify byte-for-byte IPA preservation")

    return errors


def audit_build_directory(build_directory):
    directory = Path(build_directory)
    cache_path = directory / "CMakeCache.txt"
    project_path = directory / "RxProbe.xcodeproj/project.pbxproj"
    if not cache_path.is_file() or not project_path.is_file():
        return ["generated RxProbe Xcode project or CMake cache is missing"]
    cache = {}
    for line in cache_path.read_text().splitlines():
        if line and not line.startswith("//") and not line.startswith("#") and "=" in line:
            key, value = line.split("=", 1)
            key = key.split(":", 1)[0]
            cache[key] = value
    expected = {
        "CMAKE_GENERATOR": "Xcode",
        "CMAKE_SYSTEM_NAME": "iOS",
        "CMAKE_OSX_ARCHITECTURES": "arm64",
        "CMAKE_OSX_DEPLOYMENT_TARGET": "18.0",
    }
    errors = [f"generated CMake cache {key}={cache.get(key)!r}, expected {value!r}"
              for key, value in expected.items() if cache.get(key) != value]
    if "iphoneos" not in cache.get("CMAKE_OSX_SYSROOT", "").lower():
        errors.append("generated CMake cache does not select the iPhoneOS SDK")
    project = project_path.read_text()
    if "CLANG_LINK_OBJC_RUNTIME = NO;" not in project:
        errors.append("generated Xcode project does not disable duplicate Objective-C runtime autolinking")
    if "@executable_path/Frameworks" not in project:
        errors.append("generated Xcode project does not resolve embedded frameworks from the app bundle")
    for framework in FRAMEWORKS:
        if framework not in project:
            errors.append(f"generated Xcode project is missing the {framework} framework dependency")
    if "RxReference" not in project:
        errors.append("generated Xcode project does not contain the embedded RxReference framework")
    return errors


def audit_build_log(build_log):
    if isinstance(build_log, Path):
        text = build_log.read_text(errors="replace")
    elif isinstance(build_log, str) and "\n" not in build_log and Path(build_log).is_file():
        text = Path(build_log).read_text(errors="replace")
    else:
        text = str(build_log)
    return [description for pattern, description in KNOWN_BUILD_DIAGNOSTICS if pattern.search(text)]


def main():
    parser = argparse.ArgumentParser(description="Run local RxProbe source and generated-build preflight checks")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--build-dir", type=Path)
    parser.add_argument("--build-log", type=Path)
    arguments = parser.parse_args()
    errors = audit_project(arguments.root)
    if arguments.build_dir:
        errors.extend(audit_build_directory(arguments.build_dir))
    if arguments.build_log:
        errors.extend(audit_build_log(arguments.build_log))
    if errors:
        print("RxProbe preflight failed:", file=sys.stderr)
        for error in errors:
            print(f"- {error}", file=sys.stderr)
        return 1
    print("RxProbe source, dependency, packaging and requested generated-build preflight checks passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
