#include <gtest/gtest.h>

#include "logforge/timestamp.hpp"

using namespace logforge;

static std::string round_trip(std::string_view text) {
    const auto time = parse_timestamp(text);
    return time ? format_timestamp(*time) : "invalid";
}

TEST(TimestampTest, ParsesCommonForms) {
    EXPECT_EQ(round_trip("2026-01-15 10:22:01"), "2026-01-15T10:22:01.000Z");
    EXPECT_EQ(round_trip("2026-01-15T10:22:01.5Z"), "2026-01-15T10:22:01.500Z");
    EXPECT_EQ(round_trip("2026-01-15"), "2026-01-15T00:00:00.000Z");
}

TEST(TimestampTest, AppliesZoneOffsets) {
    EXPECT_EQ(round_trip("2026-01-01T01:30:00+03:00"), "2025-12-31T22:30:00.000Z");
}

TEST(TimestampTest, ValidatesCalendarAndClock) {
    EXPECT_EQ(round_trip("2026-02-29"), "invalid");
    EXPECT_EQ(round_trip("2028-02-29"), "2028-02-29T00:00:00.000Z");
    EXPECT_EQ(round_trip("2026-01-01 24:00:00"), "invalid");
}

TEST(TimestampTest, UpperDateBoundCoversWholeDay) {
    EXPECT_EQ(format_timestamp(*parse_bound("2026-01-15", true)), "2026-01-15T23:59:59.999Z");
    EXPECT_FALSE(parse_bound("2026-01-15junk", false).has_value());
}
