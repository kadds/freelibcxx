#include "freelibcxx/span.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace freelibcxx;

TEST_CASE("span conversion assignment", "span")
{
    char data[4] = {'a', 'b', 'c', 'd'};
    span<char> source(data, 4);
    span<const char> target;
    target = source;
    REQUIRE(target.size() == 4);
    REQUIRE(target[2] == 'c');

    auto &returned = (target = source);
    REQUIRE(&returned == &target);
    REQUIRE(returned.size() == 4);
}

TEST_CASE("span access and subspan", "span")
{
    char data[4] = {'a', 'b', 'c', 'd'};
    span<char> view(data, 4);
    REQUIRE(view[0] == 'a');

    const span<char> const_view(data, 4);
    REQUIRE(const_view[1] == 'b');

    auto tail = view.subspan(2);
    REQUIRE(tail.size() == 2);
    REQUIRE(tail[0] == 'c');

    auto empty_tail = view.subspan(4);
    REQUIRE(empty_tail.size() == 0);

    auto middle = view.subspan(1, 2);
    REQUIRE(middle.size() == 2);
    REQUIRE(middle[1] == 'c');
}
