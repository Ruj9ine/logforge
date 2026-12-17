#include <gtest/gtest.h>

#include <stdexcept>

#include "logforge/line_reader.hpp"
#include "temp_file.hpp"

using namespace logforge;

TEST(LineReaderTest, HandlesCrlfAndMissingFinalNewline) {
    const TempFile file("one\r\ntwo\n\nthree");
    LineReader reader(file.path());
    std::string line, joined;
    while (reader.next(line)) joined += line + "|";
    EXPECT_EQ(joined, "one|two||three|");
}

TEST(LineReaderTest, TruncatesOverlongLines) {
    const TempFile file(std::string(LineReader::kMaxLine * 3, 'x') + "\nok\n");
    LineReader reader(file.path());
    std::string line;
    ASSERT_TRUE(reader.next(line));
    EXPECT_EQ(line.size(), LineReader::kMaxLine);
    ASSERT_TRUE(reader.next(line));
    EXPECT_EQ(line, "ok");
    EXPECT_EQ(reader.truncated_lines(), 1U);
}

TEST(LineReaderTest, ThrowsForMissingFile) {
    EXPECT_THROW(LineReader("no/such/file.log"), std::runtime_error);
}

TEST(LineReaderTest, JoinsLinesThatCrossBlockBoundaries) {
    const std::string first((1U << 18) - 1, 'a');
    const TempFile file(first + "\r\n" + "second\n");
    LineReader reader(file.path());
    std::string line;
    ASSERT_TRUE(reader.next(line));
    EXPECT_EQ(line, first);
    ASSERT_TRUE(reader.next(line));
    EXPECT_EQ(line, "second");
    EXPECT_FALSE(reader.next(line));
}
