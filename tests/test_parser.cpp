#include <gtest/gtest.h>

#include "logforge/parser.hpp"

using namespace logforge;

TEST(ParserTest, ParsesTimestampLevelAndComponent) {
    const auto e = parse_line("2026-01-15 10:22:01 ERROR [db] connection lost");
    EXPECT_TRUE(e.timestamp.has_value());
    EXPECT_EQ(e.level, LogLevel::Error);
    EXPECT_EQ(e.component, "db");
    EXPECT_EQ(e.message, "connection lost");
}

TEST(ParserTest, ParsesBracketedForm) {
    const auto e = parse_line("[2026-01-15T10:22:01Z] [WARN] disk almost full");
    EXPECT_EQ(e.level, LogLevel::Warn);
    EXPECT_EQ(e.message, "disk almost full");
}

TEST(ParserTest, KeepsUnstructuredLines) {
    const auto e = parse_line("    at Foo.bar(Foo.java:10)");
    EXPECT_FALSE(e.structured);
    EXPECT_EQ(e.level, LogLevel::Unknown);
    EXPECT_EQ(e.raw, "    at Foo.bar(Foo.java:10)");
}

TEST(ParserTest, FlagsImpossibleDateAsMalformed) {
    const auto e = parse_line("2026-13-40 99:99:99 ERROR boom");
    EXPECT_TRUE(e.malformed);
    EXPECT_FALSE(e.timestamp.has_value());
    EXPECT_EQ(e.level, LogLevel::Error);
}

TEST(ParserTest, ParsesJsonWithEscapesAndNestedValues) {
    const auto e = parse_line(
        R"({"ts":"2026-01-15T10:00:00Z","level":"error","ctx":{"a":[1,"}"]},"msg":"bad \"id\""})");
    EXPECT_EQ(e.level, LogLevel::Error);
    EXPECT_EQ(e.message, "bad \"id\"");
    EXPECT_FALSE(e.malformed);
}

TEST(ParserTest, RecoversFromBrokenJson) {
    for (const char* line : {"{", "{\"level\":", "{\"msg\":\"x", "{\"a\":\"\\u12", "{\"a\":{"}) {
        const auto e = parse_line(line);
        EXPECT_TRUE(e.malformed) << line;
        EXPECT_EQ(e.message, line);
    }
}

TEST(ParserTest, ParsesLogfmt) {
    const auto e = parse_line("level=warn service=api msg=\"slow request\" ms=900");
    EXPECT_EQ(e.level, LogLevel::Warn);
    EXPECT_EQ(e.component, "api");
    EXPECT_EQ(e.message, "slow request");
}
