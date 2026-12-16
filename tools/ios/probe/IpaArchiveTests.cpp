#include "IpaArchive.hpp"
#include "Probe.hpp"
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>

std::vector<std::uint8_t> ApplicationMachO() {
    std::vector<std::uint8_t> bytes(56);
    const auto put = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t index = 0; index < 4; ++index) bytes[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
    };
    put(0, 0xfeedfacf);
    put(4, 0x0100000c);
    put(12, 2);
    put(16, 1);
    put(20, 24);
    put(32, 0x32);
    put(36, 24);
    put(40, 2);
    put(44, 18u << 16);
    put(48, 18u << 16);
    return bytes;
}

int main() {
    const std::vector<std::uint8_t> shaFixture{'a', 'b', 'c'};
    if (Sha256Hex(shaFixture) != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
        throw std::runtime_error("SHA-256 metadata helper failed its standard vector");
    const auto root = std::filesystem::temp_directory_path() / "rx-ipa-archive-tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    const auto archive = root / "test.ipa";
    const auto challenge = BuildProbe(0x5a3c);
    if (InterpretProbe(challenge) != 0x5a3c) throw std::runtime_error("generated challenge encoding mismatch");
    SignatureSummary(challenge, true);
    const std::vector<RxIpa::Entry> application{
        {"Payload/RxProbe.app/Info.plist", {'p'}, false},
        {"Payload/RxProbe.app/RxProbe", ApplicationMachO(), false, 0100755},
        {"Payload/RxProbe.app/Frameworks/RxReference.framework/RxReference", challenge, false}
    };
    const auto validated = RxIpa::ValidateTemplate(application, "com.recompilex.RxProbe", "RxProbe");
    if (validated.appRoot != "Payload/RxProbe.app/" || validated.executablePath != "Payload/RxProbe.app/RxProbe")
        throw std::runtime_error("valid template paths were not returned");
    auto genericApplication = application;
    genericApplication.pop_back();
    const auto genericTemplate = RxIpa::ValidateApplicationTemplate(genericApplication, "com.example.NativeApp", "RxProbe");
    if (genericTemplate.appRoot != "Payload/RxProbe.app/" || !genericTemplate.referencePath.empty())
        throw std::runtime_error("generic application template validation was not reusable");
    bool requiredFileRejected = false;
    try { RxIpa::ValidateApplicationTemplate(genericApplication, "com.example.NativeApp", "RxProbe", {"Frameworks/required.dylib"}); }
    catch (const std::runtime_error&) { requiredFileRejected = true; }
    if (!requiredFileRejected) throw std::runtime_error("template missing a required file was accepted");
    bool metadataRejected = false;
    try { RxIpa::ValidateTemplate(application, "invalid.bundle", "RxProbe"); }
    catch (const std::runtime_error&) { metadataRejected = true; }
    if (!metadataRejected) throw std::runtime_error("invalid template bundle metadata was accepted");
    auto missingFramework = application;
    missingFramework.pop_back();
    bool missingRejected = false;
    try { RxIpa::ValidateTemplate(missingFramework, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { missingRejected = true; }
    if (!missingRejected) throw std::runtime_error("template without reference framework was accepted");
    auto wrongSubtype = application;
    wrongSubtype[1].data[8] = 2;
    bool subtypeRejected = false;
    try { RxIpa::ValidateTemplate(wrongSubtype, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { subtypeRejected = true; }
    if (!subtypeRejected) throw std::runtime_error("nonstandard ARM64 subtype was accepted");
    auto wrongPlatform = application;
    wrongPlatform[1].data[40] = 7;
    bool platformRejected = false;
    try { RxIpa::ValidateTemplate(wrongPlatform, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { platformRejected = true; }
    if (!platformRejected) throw std::runtime_error("non-iOS template platform was accepted");
    auto incompatibleMinimum = application;
    incompatibleMinimum[1].data[46] = 19;
    bool minimumRejected = false;
    try { RxIpa::ValidateTemplate(incompatibleMinimum, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { minimumRejected = true; }
    if (!minimumRejected) throw std::runtime_error("template with a newer minimum iOS was accepted");
    auto platformTools = application;
    platformTools[1].data.resize(64);
    platformTools[1].data[20] = 32;
    platformTools[1].data[36] = 32;
    platformTools[1].data[52] = 1;
    RxIpa::ValidateTemplate(platformTools, "com.recompilex.RxProbe", "RxProbe");
    auto nonExecutable = application;
    nonExecutable[1].mode = 0100644;
    bool permissionRejected = false;
    try { RxIpa::ValidateTemplate(nonExecutable, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { permissionRejected = true; }
    if (!permissionRejected) throw std::runtime_error("non-executable app binary was accepted");
    auto signedTemplate = application;
    auto& signedImage = signedTemplate[1].data;
    signedImage.resize(72);
    const auto putSigned = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t index = 0; index < 4; ++index) signedImage[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
    };
    putSigned(16, 2);
    putSigned(20, 40);
    putSigned(56, 0x1d);
    putSigned(60, 16);
    bool signatureRejected = false;
    try { RxIpa::ValidateTemplate(signedTemplate, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { signatureRejected = true; }
    if (!signatureRejected) throw std::runtime_error("signed executable template was accepted");
    auto duplicatePlatform = application;
    auto& duplicateImage = duplicatePlatform[1].data;
    duplicateImage.resize(80);
    const auto put = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t index = 0; index < 4; ++index) duplicateImage[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
    };
    put(16, 2);
    put(20, 48);
    put(56, 0x32);
    put(60, 24);
    put(64, 2);
    put(68, 18u << 16);
    put(72, 18u << 16);
    bool duplicatePlatformRejected = false;
    try { RxIpa::ValidateTemplate(duplicatePlatform, "com.recompilex.RxProbe", "RxProbe"); }
    catch (const std::runtime_error&) { duplicatePlatformRejected = true; }
    if (!duplicatePlatformRejected) throw std::runtime_error("duplicate platform commands were accepted");
    const std::vector<RxIpa::Entry> source{
        {"Payload/", {}, true},
        {"Payload/RxProbe.app/Info.plist", {'p', 'l', 'i', 's', 't'}, false, 0100640},
        {"Payload/RxProbe.app/RxProbe", ApplicationMachO(), false, 0100755},
        {"Payload/RxProbe.app/Frameworks/RxReference.framework/RxReference", BuildProbe(42), false, 0100755}
    };
    RxIpa::Write(archive, source);
    auto entries = RxIpa::Read(archive);
    if (entries.size() != source.size()) throw std::runtime_error("round-trip entry count mismatch");
    if ((entries[2].mode & 0111) == 0) throw std::runtime_error("executable permission was not preserved");
    RxIpa::ValidateTemplate(entries, "com.recompilex.RxProbe", "RxProbe");
    const auto originalExecutable = entries[2].data;
    const auto originalReference = entries[3].data;
    const auto originalInfoMode = entries[1].mode;
    const auto challengeHash = Sha256Hex(challenge);
    const std::string challengeRecord = "{\"challenge\":23100,\"expected\":23100,\"sha256\":\"" + challengeHash + "\"}";
    RxIpa::Replace(entries, {"Payload/RxProbe.app/Info.plist", {'n', 'e', 'w'}, false});
    RxIpa::Replace(entries, {"Payload/RxProbe.app/Frameworks/RxProbeChallenge.dylib", challenge, false, 0100755});
    RxIpa::Replace(entries, {"Payload/RxProbe.app/Frameworks/RxProbeChallenge.json",
        std::vector<std::uint8_t>(challengeRecord.begin(), challengeRecord.end()), false});
    const auto output = root / "replacement.ipa";
    RxIpa::Write(output, entries);
    const auto result = RxIpa::Read(output);
    if (result.size() != source.size() + 2) throw std::runtime_error("replacement entries missing");
    if (result[2].data != originalExecutable || result[3].data != originalReference)
        throw std::runtime_error("IPA packaging changed the template executable or bundled reference");
    if (result[1].mode != originalInfoMode) throw std::runtime_error("replacing Info.plist changed its file mode");
    const auto packaged = std::find_if(result.begin(), result.end(), [](const auto& entry) { return entry.path.ends_with("RxProbeChallenge.dylib"); });
    if (packaged == result.end() || packaged->data != challenge || InterpretProbe(packaged->data) != 0x5a3c)
        throw std::runtime_error("generated challenge did not survive IPA packaging");
    const auto packagedRecord = std::find_if(result.begin(), result.end(), [](const auto& entry) { return entry.path.ends_with("RxProbeChallenge.json"); });
    if (packagedRecord == result.end() || std::string(packagedRecord->data.begin(), packagedRecord->data.end()) != challengeRecord)
        throw std::runtime_error("challenge integrity record did not survive IPA packaging");
    if (challengeHash != Sha256Hex(packaged->data) || challengeRecord.find(challengeHash) == std::string::npos)
        throw std::runtime_error("challenge binary hash does not match its packaged integrity record");
    if (RxIpa::SafePath("Payload/RxProbe.app/Frameworks/new.dylib") == false ||
        RxIpa::SafePath("../escape") || RxIpa::SafePath("/absolute") || RxIpa::SafePath("a\\b") ||
        RxIpa::SafePath("a/./b") || RxIpa::SafePath("a//b") || RxIpa::SafePath("a//"))
        throw std::runtime_error("ZIP path validation failure");
    bool pathConflictRejected = false;
    try {
        auto conflicting = source;
        conflicting.push_back({"Payload/RxProbe.app/Frameworks", {1}, false});
        RxIpa::Write(root / "conflict.ipa", conflicting);
    } catch (const std::runtime_error&) { pathConflictRejected = true; }
    if (!pathConflictRejected) throw std::runtime_error("ZIP file and child-path conflict was accepted");
    bool directoryDataRejected = false;
    try {
        RxIpa::Write(root / "directory-data.ipa", {{"Payload/", {1}, true}});
    } catch (const std::runtime_error&) { directoryDataRejected = true; }
    if (!directoryDataRejected) throw std::runtime_error("directory entry with data was accepted");
    bool overwriteRejected = false;
    try { RxIpa::Write(output, result); } catch (const std::runtime_error&) { overwriteRejected = true; }
    if (!overwriteRejected) throw std::runtime_error("existing output was overwritten");
    RxIpa::Limits small;
    small.expandedBytes = 1;
    bool boundRejected = false;
    try { RxIpa::Read(archive, small); } catch (const std::runtime_error&) { boundRejected = true; }
    if (!boundRejected) throw std::runtime_error("expanded archive bound was not enforced");
    const auto failedOutput = root / "failed.ipa";
    auto tiny = RxIpa::Limits{};
    tiny.entryBytes = 1;
    bool writeRejected = false;
    try { RxIpa::Write(failedOutput, source, tiny); } catch (const std::runtime_error&) { writeRejected = true; }
    bool temporaryRemains = false;
    for (const auto& item : std::filesystem::directory_iterator(root))
        if (item.path().filename().string().starts_with(".recompilex-tmp-")) temporaryRemains = true;
    if (!writeRejected || std::filesystem::exists(failedOutput) || temporaryRemains)
        throw std::runtime_error("failed archive write left output or temporary files");
    std::atomic_bool cancelled{true};
    auto cancelledLimits = RxIpa::Limits{};
    cancelledLimits.cancelled = &cancelled;
    bool cancellationRejected = false;
    const auto cancelledOutput = root / "cancelled.ipa";
    try { RxIpa::Write(cancelledOutput, source, cancelledLimits); }
    catch (const std::runtime_error&) { cancellationRejected = true; }
    if (!cancellationRejected || std::filesystem::exists(cancelledOutput))
        throw std::runtime_error("cancelled archive write created output");
    auto corrupt = std::filesystem::path(output);
    corrupt += ".corrupt";
    std::filesystem::copy_file(archive, corrupt);
    {
        std::fstream file(corrupt, std::ios::binary | std::ios::in | std::ios::out);
        file.seekp(45);
        char byte{};
        file.read(&byte, 1);
        file.seekp(45);
        byte ^= 0x40;
        file.write(&byte, 1);
    }
    bool corruptionRejected = false;
    try { RxIpa::Read(corrupt); } catch (const std::runtime_error&) { corruptionRejected = true; }
    if (!corruptionRejected) throw std::runtime_error("corrupt archive was accepted");
    std::filesystem::remove_all(root);
}
