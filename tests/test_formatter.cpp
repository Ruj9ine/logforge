#include <gtest/gtest.h>

#include "logforge/formatter.hpp"
#include "logforge/parser.hpp"

using namespace logforge;

TEST(FormatterTest, EscapesJsonAndReplacesInvalidUtf8) {
    std::string out;
    append_json_string(out, "a\"b\\c\n\xFF\xC3\xA9");
    EXPECT_EQ(out, "\"a\\\"b\\\\c\\u000a\xEF\xBF\xBD\xC3\xA9\"");
}

TEST(FormatterTest, QuotesCsvFields) {
    std::string out;
    append_entry(out, OutputFormat::Csv, parse_line("INFO said \"hi\", left"), "a.log", 3);
    EXPECT_EQ(out, "a.log,3,,INFO,,\"said \"\"hi\"\", left\"\n");
}
