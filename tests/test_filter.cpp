#include <gtest/gtest.h>

#include "logforge/filter.hpp"
#include "logforge/parser.hpp"

using namespace logforge;

static const LogEntry kEntry = parse_line("2026-01-15 10:00:00 WARN Disk Almost Full");

TEST(FilterTest, DefaultMatchesEverything) { EXPECT_TRUE(Filter{}.matches(kEntry)); }

TEST(FilterTest, FiltersByLevel) {
    Filter f;
    f.min_level = LogLevel::Error;
    EXPECT_FALSE(f.matches(kEntry));
    f.min_level = LogLevel::Info;
    EXPECT_TRUE(f.matches(kEntry));
    f.level_mask = 1U << static_cast<unsigned>(LogLevel::Info);
    EXPECT_FALSE(f.matches(kEntry));
}

TEST(FilterTest, FiltersByDateAndDropsUndatedLines) {
    Filter f;
    f.since = parse_bound("2026-01-15", false);
    f.until = parse_bound("2026-01-15", true);
    EXPECT_TRUE(f.matches(kEntry));
    EXPECT_FALSE(f.matches(parse_line("no date here")));
}

TEST(FilterTest, SearchesText) {
    Filter f;
    f.text = "disk almost";
    EXPECT_FALSE(f.matches(kEntry));
    f.ignore_case = true;
    EXPECT_TRUE(f.matches(kEntry));
}
