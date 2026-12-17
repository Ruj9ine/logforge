#include <gtest/gtest.h>

#include "logforge/log_level.hpp"

using namespace logforge;

TEST(LogLevelTest, ParsesAllLevelsCaseInsensitively) {
    EXPECT_EQ(parse_level("debug"), LogLevel::Debug);
    EXPECT_EQ(parse_level("Info"), LogLevel::Info);
    EXPECT_EQ(parse_level("WARNING"), LogLevel::Warn);
    EXPECT_EQ(parse_level("ERROR"), LogLevel::Error);
    EXPECT_EQ(parse_level("fatal"), LogLevel::Fatal);
}

TEST(LogLevelTest, RejectsUnknownText) {
    EXPECT_FALSE(parse_level("").has_value());
    EXPECT_FALSE(parse_level("ERRORS").has_value());
}
