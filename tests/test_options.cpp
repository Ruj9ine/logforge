#include <gtest/gtest.h>

#include "logforge/options.hpp"
#include "temp_file.hpp"

using namespace logforge;

TEST(OptionsTest, LoadsConfigFile) {
    const TempFile file("# comment\nlevel = warn,error\nformat=json\n\ntop = 3\n");
    Options o;
    load_config(file.path(), o);
    EXPECT_EQ(o.format, OutputFormat::Json);
    EXPECT_EQ(o.top, 3U);
    EXPECT_NE(o.filter.level_mask, 0U);
}

TEST(OptionsTest, RejectsBadValues) {
    Options o;
    for (const char* value : {"-1", "abc", "", "999"}) {
        EXPECT_THROW(apply_option(o, "threads", value), UsageError) << value;
    }
    EXPECT_THROW(apply_option(o, "level", "warn,"), UsageError);
    EXPECT_THROW(apply_option(o, "since", "yesterday"), UsageError);
    EXPECT_THROW(apply_option(o, "colour", "red"), UsageError);
}
