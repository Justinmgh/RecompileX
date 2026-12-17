#include "Toolchain.hpp"
#include "clang/Basic/Diagnostic.h"
#include "clang/Basic/DiagnosticOptions.h"
#include "clang/Driver/Compilation.h"
#include "clang/Driver/Driver.h"
#include "clang/Driver/Job.h"
#include "clang/Driver/Tool.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/CompilerInvocation.h"
#include "clang/Frontend/TextDiagnosticPrinter.h"
#include "clang/FrontendTool/Utils.h"
#include "lld/Common/Driver.h"
#include "llvm/ADT/IntrusiveRefCntPtr.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/VirtualFileSystem.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Support/thread.h"
#include "llvm/TargetParser/Host.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iterator>
#include <mutex>
#include <optional>
#include <stdexcept>

LLD_HAS_DRIVER(macho)

int cc1as_main(llvm::ArrayRef<const char*> Argv, const char* Argv0, void* MainAddr);

namespace RxToolchain {

namespace {

constexpr unsigned ThreadStackBytes = 16u << 20;

std::once_flag targetsInitialized;
std::mutex assemblerLock;
std::mutex linkerLock;

void InitializeTargets() {
    std::call_once(targetsInitialized, [] {
        llvm::InitializeAllTargetInfos();
        llvm::InitializeAllTargets();
        llvm::InitializeAllTargetMCs();
        llvm::InitializeAllAsmPrinters();
        llvm::InitializeAllAsmParsers();
    });
}

std::vector<const char*> Pointers(const std::vector<std::string>& arguments) {
    if (arguments.empty()) throw std::invalid_argument("no tool arguments");
    std::vector<const char*> pointers;
    pointers.reserve(arguments.size());
    for (const auto& argument : arguments) pointers.push_back(argument.c_str());
    return pointers;
}

}

std::vector<VirtualFile> LoadHeaders(const std::filesystem::path& rxIncludeDirectory) {
    std::vector<VirtualFile> files;
    for (const auto& entry : std::filesystem::directory_iterator(rxIncludeDirectory)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".hpp") continue;
        std::ifstream input(entry.path(), std::ios::binary);
        if (!input) throw std::runtime_error("cannot read " + entry.path().string());
        files.push_back({std::string(HeaderRoot) + "/rx/" + entry.path().filename().string(),
                         std::string(std::istreambuf_iterator<char>(input), {})});
    }
    if (files.empty()) throw std::runtime_error("no rx headers in " + rxIncludeDirectory.string());
    std::sort(files.begin(), files.end(), [](const VirtualFile& left, const VirtualFile& right) { return left.path < right.path; });
    return files;
}

std::vector<std::string> GameCompileArguments(const std::filesystem::path& source, const std::filesystem::path& object,
                                              const std::filesystem::path& generatedDirectory) {
    return {"clang++", std::string("--target=") + GameTarget, "-std=c++20", "-w", "-O1", "-ffp-contract=off", "-fPIC",
            "-mcpu=apple-a12", "-nostdinc", "-nostdinc++", "-DRX_FREESTANDING", "-I", HeaderRoot, "-I", generatedDirectory.string(),
            "-c", source.string(), "-o", object.string()};
}

std::vector<std::string> GameAssembleArguments(const std::filesystem::path& source, const std::filesystem::path& object,
                                               const std::filesystem::path& includeDirectory) {
    return {"clang", std::string("--target=") + GameTarget, "-c", "-I", includeDirectory.string(), source.string(), "-o", object.string()};
}

std::vector<std::string> GameLinkArguments(const std::vector<std::filesystem::path>& objects,
                                           const std::vector<std::filesystem::path>& inputs, const std::filesystem::path& output) {
    std::vector<std::string> arguments{"ld64.lld", "-dylib", "-arch", "arm64", "-platform_version", "ios", "18.0", "18.0",
                                       "-install_name", "@rpath/Game.dylib", "-rpath", "@loader_path", "-o", output.string()};
    for (const auto& path : objects) arguments.push_back(path.string());
    for (const auto& path : inputs) arguments.push_back(path.string());
    return arguments;
}

Result Compile(const std::vector<std::string>& arguments, const std::vector<VirtualFile>& files) {
    const auto argv = Pointers(arguments);
    InitializeTargets();
    Result result;
    llvm::raw_string_ostream stream(result.diagnostics);
    auto options = llvm::makeIntrusiveRefCnt<clang::DiagnosticOptions>();
    clang::DiagnosticsEngine diagnostics(llvm::makeIntrusiveRefCnt<clang::DiagnosticIDs>(), options,
                                         new clang::TextDiagnosticPrinter(stream, options.get()));
    auto memory = llvm::makeIntrusiveRefCnt<llvm::vfs::InMemoryFileSystem>();
    for (const auto& file : files)
        if (!memory->addFile(file.path, 0, llvm::MemoryBuffer::getMemBufferCopy(file.contents, file.path)))
            throw std::invalid_argument("conflicting virtual file " + file.path);
    auto overlay = llvm::makeIntrusiveRefCnt<llvm::vfs::OverlayFileSystem>(llvm::vfs::getRealFileSystem());
    overlay->pushOverlay(memory);
    clang::driver::Driver driver(argv.front(), llvm::sys::getDefaultTargetTriple(), diagnostics, "RecompileX compiler", overlay);
    std::unique_ptr<clang::driver::Compilation> compilation(driver.BuildCompilation(argv));
    if (!compilation || compilation->containsError() || diagnostics.hasErrorOccurred()) return result;
    const auto run = [&](const clang::driver::Command& job) {
        const std::string tool = job.getCreator().getName();
        std::vector<const char*> frontend(job.getArguments().begin(), job.getArguments().end());
        const std::string_view mode = frontend.empty() ? std::string_view() : std::string_view(frontend.front());
        if (tool == "clang::as" && mode == "-cc1as") {
            stream.flush();
            std::lock_guard lock(assemblerLock);
            if (cc1as_main(llvm::ArrayRef(frontend).drop_front(), argv.front(), nullptr) == 0) return true;
            stream << "error: the assembler failed; its messages went to standard error\n";
            return false;
        }
        if (tool != "clang" || mode != "-cc1") {
            stream << "error: unsupported compile job " << tool << '\n';
            return false;
        }
        std::erase_if(frontend, [](const char* argument) { return std::string_view(argument) == "-disable-free"; });
        auto instance = std::make_unique<clang::CompilerInstance>();
        if (!clang::CompilerInvocation::CreateFromArgs(instance->getInvocation(), llvm::ArrayRef(frontend).drop_front(), diagnostics, argv.front()))
            return false;
        instance->createDiagnostics(new clang::TextDiagnosticPrinter(stream, &instance->getDiagnosticOpts()), true);
        instance->createFileManager(overlay);
        return clang::ExecuteCompilerInvocation(instance.get());
    };
    result.success = !compilation->getJobs().empty();
    for (const auto& job : compilation->getJobs()) {
        if (!run(job)) {
            result.success = false;
            break;
        }
    }
    if (!result.success) compilation->CleanupFileMap(compilation->getFailureResultFiles(), nullptr, false);
    compilation->CleanupFileList(compilation->getTempFiles(), false);
    stream.flush();
    return result;
}

std::vector<Result> CompileAll(const std::vector<std::vector<std::string>>& commands, const std::vector<VirtualFile>& files, unsigned jobs,
                               const std::atomic_bool* cancelled, const std::function<void(std::size_t, const Result&)>& finished) {
    std::vector<Result> results(commands.size());
    std::atomic_size_t next = 0;
    std::atomic_bool failed = false;
    std::mutex reportLock;
    const auto work = [&] {
        for (;;) {
            if (failed.load() || (cancelled && cancelled->load())) return;
            const auto index = next.fetch_add(1);
            if (index >= commands.size()) return;
            Result result;
            try {
                result = Compile(commands[index], files);
            } catch (const std::exception& error) {
                result.diagnostics = std::string("error: ") + error.what() + '\n';
            }
            if (!result.success) failed = true;
            std::lock_guard lock(reportLock);
            results[index] = std::move(result);
            if (finished) finished(index, results[index]);
        }
    };
    std::vector<llvm::thread> threads;
    const auto count = std::max(1u, std::min<unsigned>(jobs, static_cast<unsigned>(commands.size())));
    for (unsigned index = 0; index < count; ++index) threads.emplace_back(std::optional<unsigned>(ThreadStackBytes), work);
    for (auto& thread : threads) thread.join();
    return results;
}

Result Link(const std::vector<std::string>& arguments) {
    const auto argv = Pointers(arguments);
    InitializeTargets();
    std::string output;
    std::string errors;
    llvm::raw_string_ostream out(output);
    llvm::raw_string_ostream err(errors);
    lld::Result code{};
    {
        std::lock_guard lock(linkerLock);
        code = lld::lldMain(argv, out, err, {{lld::Darwin, &lld::macho::link}});
    }
    out.flush();
    err.flush();
    return {code.retCode == 0, code.canRunAgain, output + errors};
}

}
