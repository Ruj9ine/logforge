// Times the pipeline on a given file: logforge_bench <file> [repeats]
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

#include "logforge/line_reader.hpp"
#include "logforge/pipeline.hpp"

namespace {

template <typename F>
double median_ms(int repeats, F&& work) {
    std::vector<double> times;
    for (int i = 0; i < repeats; ++i) {
        const auto start = std::chrono::steady_clock::now();
        work();
        times.push_back(std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - start).count());
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

}  // namespace

int main(int argc, char** argv) {
    using namespace logforge;
    if (argc < 2) {
        std::fprintf(stderr, "usage: logforge_bench <file> [repeats]\n");
        return 2;
    }
    const int repeats = argc > 2 ? std::max(1, std::atoi(argv[2])) : 5;
    try {
        const double mib =
            static_cast<double>(std::filesystem::file_size(argv[1])) / (1024.0 * 1024.0);
        const auto report = [&](const char* name, unsigned threads, double ms) {
            std::printf("%-8s threads=%-3u %9.1f ms %8.1f MiB/s\n", name, threads, ms,
                        mib / (ms / 1000.0));
        };
        report("read", 1, median_ms(repeats, [&] {
                   LineReader reader(argv[1]);
                   std::string line;
                   while (reader.next(line)) {
                   }
               }));
        const unsigned hardware = std::max(1U, std::thread::hardware_concurrency());
        std::vector<unsigned> counts{1, 2, 4};
        if (hardware > 4) counts.push_back(hardware);
        for (const unsigned threads : counts) {
            PipelineOptions job;
            job.files = {argv[1]};
            job.threads = threads;
            report("stats", threads, median_ms(repeats, [&] { run_pipeline(job); }));
        }
        std::printf("hardware threads: %u\n", hardware);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
