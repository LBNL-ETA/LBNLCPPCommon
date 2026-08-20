#include <gtest/gtest.h>
#include <lbnl/optional.hxx>
#include <optional>
#include <string>

TEST(OptionalExtTransformTest, Transform_TransformsValue)
{
    std::optional<int> opt = 10;
    auto result = lbnl::extend(opt).transform([](int x) {
        return std::to_string(x);
    });

    ASSERT_TRUE(result.raw().has_value());
    EXPECT_EQ(result.raw().value(), "10");
}

TEST(OptionalExtTransformTest, Transform_SkipsOnEmpty)
{
    std::optional<int> opt;
    auto result = lbnl::extend(opt).transform([](int x) {
        return x * 2;
    });

    EXPECT_FALSE(result.raw().has_value());
}

TEST(OptionalExtTransformTest, TransformOnLvalueAndTemporaryAgree)
{
    std::optional<int> opt = 5;
    const auto held{lbnl::extend(opt)};

    auto lvalue_result = held.transform([](int x) { return x + 1; });
    auto temporary_result = lbnl::extend(opt).transform([](int x) { return x + 1; });

    ASSERT_TRUE(lvalue_result.raw().has_value());
    ASSERT_TRUE(temporary_result.raw().has_value());
    EXPECT_EQ(lvalue_result.raw().value(), temporary_result.raw().value());
}
