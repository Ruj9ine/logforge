#include <gtest/gtest.h>

#include <sstream>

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
