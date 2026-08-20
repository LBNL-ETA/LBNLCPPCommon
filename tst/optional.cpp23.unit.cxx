#include <optional>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include <lbnl/optional.hxx>

// The C++23-shaped monadic paths: and_then takes an optional-returning
// function, or_else takes an optional-returning fallback, transform takes a
// plain-value function, and the &&-qualified overloads move the payload. These
// call sites must survive the eventual std::optional cutover by deleting
// nothing but the lbnl::extend() lift.

namespace
{
    struct Probe
    {
        int copies{0};
        int moves{0};

        Probe() = default;

        Probe(const Probe & other) : copies{other.copies + 1}, moves{other.moves}
        {}

        Probe(Probe && other) noexcept : copies{other.copies}, moves{other.moves + 1}
        {}

        Probe & operator=(const Probe & other) = default;
        Probe & operator=(Probe && other) noexcept = default;
    };
}   // namespace

TEST(OptionalExtCpp23, AndThenWithOptionalReturningFunction)
{
    const auto result{lbnl::extend(std::optional<int>{4})
                        .and_then([](int val) { return std::optional<int>{val * 2}; })
                        .value_or(0)};
    EXPECT_EQ(8, result);
}

TEST(OptionalExtCpp23, AndThenEmptyShortCircuits)
{
    bool called{false};
    const auto result{lbnl::extend(std::optional<int>{}).and_then([&called](int val) {
        called = true;
        return std::optional<int>{val};
    })};
    EXPECT_FALSE(called);
    EXPECT_FALSE(result.has_value());
}

TEST(OptionalExtCpp23, OrElseWithOptionalReturningFallback)
{
    const auto result{lbnl::extend(std::optional<int>{})
                        .or_else([] { return std::optional<int>{5}; })
                        .value_or(0)};
    EXPECT_EQ(5, result);
}

TEST(OptionalExtCpp23, OrElseKeepsTheValueWhenPresent)
{
    const auto result{
      lbnl::extend(std::optional<int>{3}).or_else([] { return std::optional<int>{5}; })};
    EXPECT_EQ(3, result.value_or(0));
}

TEST(OptionalExtCpp23, ChainReadsLikeCpp23)
{
    const auto description{lbnl::extend(std::optional<int>{21})
                             .and_then([](int val) { return std::optional<int>{val * 2}; })
                             .transform([](int val) { return std::to_string(val); })
                             .value_or("none")};
    EXPECT_EQ("42", description);
}

TEST(OptionalExtCpp23, RvalueTransformMovesThePayload)
{
    const auto result{lbnl::extend(std::optional<Probe>{Probe{}})
                        .transform([](Probe && probe) { return std::move(probe); })};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(0, (*result).copies);
}

TEST(OptionalExtCpp23, RvalueAndThenMovesThePayload)
{
    const auto result{
      lbnl::extend(std::optional<Probe>{Probe{}}).and_then([](Probe && probe) {
          return std::optional<Probe>{std::move(probe)};
      })};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(0, (*result).copies);
}
