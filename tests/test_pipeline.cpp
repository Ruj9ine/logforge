#include <gtest/gtest.h>

#include <atomic>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "logforge/pipeline.hpp"
#include "temp_file.hpp"

using namespace logforge;

TEST(PipelineTest, FiltersAndAggregatesInOrder) {
    const TempFile file("INFO a\n\nERROR b\nINFO c\nERROR d");
    std::ostringstream out;
    PipelineOptions job;
    job.files = {file.path()};
    job.filter.min_level = LogLevel::Error;
    job.out = &out;
    const auto result = run_pipeline(job);
    EXPECT_EQ(out.str(), "ERROR b\nERROR d\n");
    EXPECT_EQ(result.scanned, 4U);
    EXPECT_EQ(result.stats.total, 2U);
}

TEST(PipelineTest, HonoursLimitAcrossBatches) {
    const TempFile file("1\n2\n3\n4\n5\n");
    std::ostringstream out;
    PipelineOptions job;
    job.files = {file.path()};
    job.out = &out;
    job.batch_lines = 2;
    job.limit = 3;
    run_pipeline(job);
    EXPECT_EQ(out.str(), "1\n2\n3\n");
}

TEST(PipelineTest, ReportsUnreadableFilesAndContinues) {
    const TempFile file("INFO ok\n");
    PipelineOptions job;
    job.files = {"no/such.log", file.path()};
    const auto result = run_pipeline(job);
    EXPECT_EQ(result.errors.size(), 1U);
    EXPECT_EQ(result.stats.total, 1U);
}

TEST(PipelineTest, ThreadCountDoesNotChangeResults) {
    std::string content;
    for (int i = 0; i < 20000; ++i) {
        content += (i % 7 == 0 ? "ERROR job " : "INFO job ") + std::to_string(i) + "\n";
    }
    const TempFile file(content);
    const auto run = [&](unsigned threads, std::uint64_t limit) {
        std::ostringstream out;
        PipelineOptions job;
        job.files = {file.path(), file.path()};
        job.out = &out;
        job.threads = threads;
        job.batch_lines = 64;
        job.limit = limit;
        const auto result = run_pipeline(job);
        return std::make_pair(out.str(), result.stats.total);
    };
    EXPECT_EQ(run(1, 0), run(8, 0));
    EXPECT_EQ(run(1, 100).first, run(8, 100).first);
}

TEST(PipelineTest, OutputFailureDoesNotDeadlock) {
    std::string content;
    for (int i = 0; i < 5000; ++i) content += "INFO x\n";
    const TempFile file(content);
    std::ostringstream out;
    out.setstate(std::ios::badbit);
    PipelineOptions job;
    job.files = {file.path()};
    job.out = &out;
    job.threads = 4;
    job.batch_lines = 8;
    EXPECT_THROW(run_pipeline(job), std::runtime_error);
}

TEST(PipelineTest, StopsWhenAsked) {
    const TempFile file("INFO a\n");
    std::atomic<bool> stop{true};
    PipelineOptions job;
    job.files = {file.path()};
    job.threads = 4;
    job.stop = &stop;
    const auto result = run_pipeline(job);
    EXPECT_TRUE(result.interrupted);
    EXPECT_EQ(result.scanned, 0U);
}
