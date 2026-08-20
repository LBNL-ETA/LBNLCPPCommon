#include <utility>

#include <gtest/gtest.h>

#include <lbnl/expected.hxx>

// The &&-qualified overloads must move the payload through the chain: an
// instrumented probe counts copies, and a chain built on temporaries has to
// reach the end with zero of them.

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

    using ProbeExpected = lbnl::ExpectedExt<Probe, int>;
    using ProbeError = lbnl::ExpectedExt<int, Probe>;
}   // namespace

TEST(ExpectedExtRvalue, AndThenMovesThePayload)
{
    const auto result{ProbeExpected{Probe{}}.and_then(
      [](Probe && probe) { return ProbeExpected{std::move(probe)}; })};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(0, result.value().copies);
}

TEST(ExpectedExtRvalue, TransformMovesThePayload)
{
    const auto result{
      ProbeExpected{Probe{}}.transform([](Probe && probe) { return std::move(probe); })};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(0, result.value().copies);
}

TEST(ExpectedExtRvalue, AndThenMovesTheErrorThrough)
{
    const auto result{ProbeError{lbnl::Unexpected{Probe{}}}.and_then(
      [](int val) { return ProbeError{val}; })};
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(0, result.error().copies);
}

TEST(ExpectedExtRvalue, OrElseMovesTheErrorIntoTheFallback)
{
    const auto result{ProbeError{lbnl::Unexpected{Probe{}}}.or_else(
      [](Probe && probe) { return ProbeError{lbnl::Unexpected{std::move(probe)}}; })};
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(0, result.error().copies);
}

TEST(ExpectedExtRvalue, TransformErrorMovesTheValueThrough)
{
    const auto result{
      ProbeExpected{Probe{}}.transform_error([](int err) { return err; })};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(0, result.value().copies);
}

TEST(ExpectedExtRvalue, ValueOrMovesTheValueOut)
{
    const auto probe{ProbeExpected{Probe{}}.value_or(Probe{})};
    EXPECT_EQ(0, probe.copies);
}

TEST(ExpectedExtRvalue, LvalueChainStillWorks)
{
    const ProbeExpected held{Probe{}};
    const auto result{held.transform([](const Probe & probe) { return probe.moves; })};
    ASSERT_TRUE(result.has_value());
}
