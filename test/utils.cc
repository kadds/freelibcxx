#include "freelibcxx/utils.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace freelibcxx;

TEST_CASE("min max clamp", "utils")
{
    REQUIRE(min(3, 5) == 3);
    REQUIRE(min(5, 3) == 3);
    REQUIRE(max(3, 5) == 5);
    REQUIRE(max(5, 3) == 5);
    REQUIRE(clamp(5, 1, 3) == 3);
    REQUIRE(clamp(0, 1, 3) == 1);
    REQUIRE(clamp(2, 1, 3) == 2);
}

TEST_CASE("power of two predicates", "utils")
{
    REQUIRE(!is_pow_of_2(0));
    REQUIRE(is_pow_of_2(1));
    REQUIRE(is_pow_of_2(2));
    REQUIRE(!is_pow_of_2(3));
    REQUIRE(is_pow_of_2(1U << 20));
    REQUIRE(!is_pow_of_2((1U << 20) + 1));
}

TEST_CASE("integer range checks", "utils")
{
    REQUIRE(in_range_of_type<int>(0));
    REQUIRE(in_range_of_type<int>(127));
    REQUIRE(in_range_of_type<int>(int64_t{1} << 40) == false);
    REQUIRE(!in_range_of_type<int>(-(int64_t{1} << 40)));
    REQUIRE(in_range_of_type<unsigned int>(0));
    REQUIRE(in_range_of_type<unsigned int>(4294967295ULL));
    REQUIRE(!in_range_of_type<unsigned int>(4294967296ULL));
    REQUIRE(!in_range_of_type<unsigned int>(-1));
    REQUIRE(in_range_of_type<int16_t>(-32768));
    REQUIRE(!in_range_of_type<int16_t>(32768));
}

TEST_CASE("ascii case conversion", "utils")
{
    REQUIRE(tolower('A') == 'a');
    REQUIRE(tolower('Z') == 'z');
    REQUIRE(tolower('0') == '0');
    REQUIRE(tolower('\n') == '\n');
    REQUIRE(toupper('a') == 'A');
    REQUIRE(toupper('z') == 'Z');
    REQUIRE(toupper('0') == '0');
    REQUIRE(toupper('\n') == '\n');
}
