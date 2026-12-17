#include <gtest/gtest.h>

#include "logforge/cli.hpp"
#include "temp_file.hpp"

using namespace logforge;

TEST(CliTest, FlagsOverrideConfigWhateverTheirOrder) {
    const TempFile config("format = json\ntop = 5\n");
    const auto o = parse_args(
        {"errors", "--top", "2", "--config", config.path().string(), "app.log"});
    EXPECT_EQ(o.top, 2U);
    EXPECT_EQ(o.format, OutputFormat::Json);
}

TEST(CliTest, SearchTakesTextFirst) {
    const auto o = parse_args({"search", "timeout", "-i", "a.log"});
    EXPECT_EQ(o.filter.text, "timeout");
    EXPECT_TRUE(o.filter.ignore_case);
}

TEST(CliTest, ReportsMistakes) {
    EXPECT_THROW(parse_args({"explode"}), UsageError);
    EXPECT_THROW(parse_args({"stats"}), UsageError);
    EXPECT_THROW(parse_args({"stats", "--top"}), UsageError);
    EXPECT_THROW(parse_args({"search"}), UsageError);
}
