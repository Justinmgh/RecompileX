#!/usr/bin/env python3
"""Exercise the actual CompileAll scheduler body using a fake compiler and threads.

This is a portable scheduling regression, not a real LLVM or iOS build.
It intentionally fails if the implementation's extraction boundaries change.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]

HARNESS = r"""
#include "Toolchain.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>
namespace llvm {
struct thread : std::thread {
    template<class Callable>
    thread(std::optional<unsigned>, Callable&& fn)
        : std::thread(std::forward<Callable>(fn)) {}
};
}
namespace RxToolchain {
constexpr unsigned ThreadStackBytes = 16u << 20;
std::atomic_int active{0}, peak{0};
Result Compile(const std::vector<std::string>& command, const std::vector<VirtualFile>&) {
    const int count = ++active;
    int previous = peak.load();
    while (previous < count && !peak.compare_exchange_weak(previous, count)) {}
    std::this_thread::sleep_for(std::chrono::milliseconds(15));
    --active;
    return {command.front() != "fail", true, ""};
}
"""
TESTS = r"""
}
int main() {
    using namespace RxToolchain;
    const std::vector<std::vector<std::string>> commands(8, {"ok"});
    for (unsigned jobs : {1u, 3u}) {
        peak = 0;
        std::vector<int> starts(8), finishes(8);
        const auto result = CompileAll(commands, {}, jobs, nullptr,
          [&](std::size_t i, const Result& r) {
             assert(starts.at(i) == 1 && r.success);
             ++finishes.at(i);
          },
          [&](std::size_t i) { ++starts.at(i); });
        assert(std::all_of(result.begin(), result.end(), [](const Result& r) { return r.success; }));
        assert(std::all_of(starts.begin(), starts.end(), [](int n) { return n == 1; }));
        assert(starts == finishes);
        assert(peak >= 1 && peak <= static_cast<int>(jobs));
        assert(active == 0);
    }
    std::atomic_bool cancelled{false};
    int started = 0, finished = 0;
    const auto cancelledResult = CompileAll(commands, {}, 1, &cancelled,
        [&](std::size_t, const Result& r) { assert(r.success); ++finished; cancelled = true; },
        [&](std::size_t) { ++started; });
    assert(started == 1 && finished == 1 && cancelledResult[0].success);
    assert(!cancelledResult[1].success);
    CompileAll(commands, {}, 3, &cancelled, {}, [&](std::size_t) { assert(false); });
    assert(CompileAll({}, {}, 3).empty());
    started = 0;
    const auto failed = CompileAll({{"fail"}, {"ok"}}, {}, 1, nullptr, {},
        [&](std::size_t) { ++started; });
    assert(started == 1 && !failed[0].success && !failed[1].success);
}
"""

class SchedulerContract(unittest.TestCase):
    def test_scheduler(self):
        toolchain = ROOT / "tools/ios/toolchain"
        source = (toolchain / "Toolchain.cpp").read_text()
        start = source.index("std::vector<Result> CompileAll(")
        end = source.index("\nResult Link(", start)
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)
            cpp = path / "scheduler.cpp"
            cpp.write_text(HARNESS + source[start:end] + TESTS)
            exe = path / "scheduler"
            subprocess.run(
                ["g++", "-std=c++20", "-pthread", "-Wall", "-Wextra", "-Werror",
                 "-I", str(toolchain), str(cpp), "-o", str(exe)], check=True, timeout=60
            )
            subprocess.run([str(exe)], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
