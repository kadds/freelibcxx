#include "freelibcxx/tuple.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>
using namespace freelibcxx;

TEST_CASE("tuple create", "tuple")
{
    tuple<int, int> tuple(1, 2);
    REQUIRE(std::get<0>(tuple) == 1);
    REQUIRE(std::get<1>(tuple) == 2);
}
TEST_CASE("make tuple with a string literal", "tuple")
{
    auto value = make_tuple("abc", 7);
    const char *text = std::get<0>(value);
    REQUIRE(text[0] == 'a');
    REQUIRE(text[1] == 'b');
    REQUIRE(text[2] == 'c');
    REQUIRE(text[3] == '\0');
    REQUIRE(std::get<1>(value) == 7);
}
