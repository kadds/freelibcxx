#include "freelibcxx/algorithm.hpp"
#include "catch2/internal/catch_run_context.hpp"
#include "common.hpp"
#include "freelibcxx/utils.hpp"
#include "freelibcxx/vector.hpp"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <random>
#include <vector>

using namespace freelibcxx;

TEST_CASE("sort small inputs", "algorithm")
{
    {
        int empty[1] = {0};
        sort(empty, empty);
        REQUIRE(true);
    }
    {
        int single[1] = {7};
        sort(single, single + 1);
        REQUIRE(single[0] == 7);
    }
    {
        int values[] = {3, 1, 2};
        sort(values, values + 3);
        REQUIRE(std::is_sorted(values, values + 3));
    }
    {
        int values[] = {8, 1, 7, 2, 6, 3, 5, 4};
        sort(values, values + 8);
        REQUIRE(std::is_sorted(values, values + 8));
    }
}

TEST_CASE("sort matches std::sort", "algorithm")
{
    std::mt19937 rng(static_cast<uint32_t>(Catch::rngSeed()));
    for (int iteration = 0; iteration < 100; iteration++)
    {
        const size_t count = rng() % 200;
        std::vector<int> values(count);
        for (auto &value : values)
            value = static_cast<int>(rng() % 32);

        std::vector<int> expected = values;
        std::sort(expected.begin(), expected.end());
        sort(values.begin(), values.end());
        REQUIRE(values == expected);
    }
}

TEST_CASE("sort handles sorted input without recursion", "algorithm")
{
    constexpr size_t count = 100000;
    std::vector<int> ascending(count);
    for (size_t i = 0; i < count; i++)
        ascending[i] = static_cast<int>(i);
    sort(ascending.begin(), ascending.end());
    REQUIRE(std::is_sorted(ascending.begin(), ascending.end()));

    std::vector<int> descending(count);
    for (size_t i = 0; i < count; i++)
        descending[i] = static_cast<int>(count - i);
    sort(descending.begin(), descending.end());
    REQUIRE(std::is_sorted(descending.begin(), descending.end()));

    std::vector<int> equal(count, 5);
    sort(equal.begin(), equal.end());
    REQUIRE(std::is_sorted(equal.begin(), equal.end()));
}

TEST_CASE("sort freelibcxx vector iterators", "algorithm")
{
    vector<int> values(&LibAllocatorV, {4, 2, 9, 1, 5, 3});
    sort(values.begin(), values.end());
    REQUIRE(values.size() == 6);
    for (size_t i = 1; i < values.size(); i++)
        REQUIRE(values[i - 1] <= values[i]);
    REQUIRE(values[0] == 1);
    REQUIRE(values[5] == 9);
}

TEST_CASE("reverse", "algorithm")
{
    int values[] = {1, 2, 3, 4, 5};
    reverse(values, values + 5);
    REQUIRE(values[0] == 5);
    REQUIRE(values[1] == 4);
    REQUIRE(values[2] == 3);
    REQUIRE(values[3] == 2);
    REQUIRE(values[4] == 1);

    int pair[] = {1, 2};
    reverse(pair, pair + 2);
    REQUIRE(pair[0] == 2);
    REQUIRE(pair[1] == 1);
}

TEST_CASE("lower and upper bound", "algorithm")
{
    vector<int> values(&LibAllocatorV, {1, 2, 2, 4, 7});
    REQUIRE(lower_bound(values.begin(), values.end(), 2) == values.begin() + 1);
    REQUIRE(upper_bound(values.begin(), values.end(), 2) == values.begin() + 3);
    REQUIRE(lower_bound(values.begin(), values.end(), 3) == values.begin() + 3);
    REQUIRE(upper_bound(values.begin(), values.end(), 7) == values.end());
    REQUIRE(lower_bound(values.begin(), values.end(), 0) == values.begin());
}

TEST_CASE("power of two helpers", "algorithm")
{
    REQUIRE(!is_pow_of_2(0));
    REQUIRE(is_pow_of_2(1));
    REQUIRE(is_pow_of_2(2));
    REQUIRE(!is_pow_of_2(3));
    REQUIRE(is_pow_of_2(64));

    REQUIRE(next_pow_of_2(0) == 1);
    REQUIRE(next_pow_of_2(1) == 1);
    REQUIRE(next_pow_of_2(2) == 2);
    REQUIRE(next_pow_of_2(3) == 4);
    REQUIRE(next_pow_of_2(5) == 8);
    REQUIRE(cur_pow_of_2(2) == 2);
    REQUIRE(cur_pow_of_2(3) == 2);
    REQUIRE(cur_pow_of_2(16) == 16);
    REQUIRE(cur_pow_of_2(17) == 16);

    const size_t capacities[] = {
        0, 1, 2, 3, 5, 100, 1UL << 25, (1UL << 25) + 1, (1UL << 26) - 1, 1UL << 26, (1UL << 27) - 1};
    for (size_t capacity : capacities)
    {
        REQUIRE(select_capacity(capacity) >= capacity);
    }
}
