#include <gtest/gtest.h>

#include "logforge/parser.hpp"
#include "logforge/stats.hpp"

using namespace logforge;

TEST(StatsTest, CountsLevelsAndGroupsErrors) {
    Stats s;
    s.add(parse_line("2026-01-02 00:00:00 ERROR user 17 failed"));
    s.add(parse_line("2026-01-01 00:00:00 FATAL user 4200 failed"));
    s.add(parse_line("just text"));
    EXPECT_EQ(s.total, 3U);
    EXPECT_EQ(s.unstructured, 1U);
    EXPECT_EQ(format_timestamp(*s.earliest), "2026-01-01T00:00:00.000Z");
    const auto top = s.top_errors(5);
    ASSERT_EQ(top.size(), 1U);
    EXPECT_EQ(top[0].first, "user # failed");
    EXPECT_EQ(top[0].second, 2U);
}

TEST(StatsTest, MergeEqualsSequentialAdd) {
    Stats a, b;
    a.add(parse_line("ERROR x"));
    b.add(parse_line("ERROR x"));
    a.merge(b);
    EXPECT_EQ(a.total, 2U);
    EXPECT_EQ(a.top_errors(1).at(0).second, 2U);
}
