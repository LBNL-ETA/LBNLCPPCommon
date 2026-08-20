#include <optional>
#include <string>

#include <gtest/gtest.h>

#include <lbnl/optional_utils.hxx>

// apply_if_present covers the "optional field -> setter" pattern that the
// monadic and_then deliberately rejects (void-returning callable).

TEST(ApplyIfPresent, InvokesWithTheContainedValue)
{
    std::string captured{};
    lbnl::apply_if_present(std::optional<std::string>{"value"},
                           [&captured](const std::string & text) { captured = text; });
    EXPECT_EQ("value", captured);
}

TEST(ApplyIfPresent, SkipsWhenEmpty)
{
    bool called{false};
    lbnl::apply_if_present(std::optional<int>{}, [&called](int) { called = true; });
    EXPECT_FALSE(called);
}
