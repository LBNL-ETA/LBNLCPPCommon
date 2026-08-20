#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <lbnl/algorithm.hxx>

// concat preserves order (unlike merge, which interleaves two sorted ranges).

TEST(Concat, PreservesOrderOfBothRanges)
{
    const std::vector<int> first{3, 1};
    const std::vector<int> second{2, 0};
    const auto result{lbnl::concat(first, second)};
    EXPECT_EQ((std::vector<int>{3, 1, 2, 0}), result);
}

TEST(Concat, EmptyFirstRange)
{
    const std::vector<std::string> first{};
    const std::vector<std::string> second{"a", "b"};
    EXPECT_EQ((std::vector<std::string>{"a", "b"}), lbnl::concat(first, second));
}

TEST(Concat, EmptySecondRange)
{
    const std::vector<int> first{7};
    const std::vector<int> second{};
    EXPECT_EQ((std::vector<int>{7}), lbnl::concat(first, second));
}

TEST(Concat, BothEmpty)
{
    const std::vector<int> first{};
    const std::vector<int> second{};
    EXPECT_TRUE(lbnl::concat(first, second).empty());
}
