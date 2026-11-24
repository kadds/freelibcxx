#include "freelibcxx/iterator.hpp"
#include "common.hpp"
#include "freelibcxx/linked_list.hpp"
#include "freelibcxx/singly_linked_list.hpp"
#include "freelibcxx/vector.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace freelibcxx;

TEST_CASE("random access iterator operations", "iterator")
{
    vector<int> values(&LibAllocatorV, {1, 2, 3, 4});
    auto it = values.begin();
    REQUIRE(*it == 1);
    REQUIRE(*(it + 2) == 3);
    REQUIRE(it[1] == 2);
    REQUIRE(*it.operator->() == 1);
    REQUIRE(&it == values.data());

    REQUIRE((it + 3) - it == 3);
    REQUIRE(it < it + 1);
    REQUIRE(it <= it);
    REQUIRE(it + 1 > it);
    REQUIRE(it + 1 >= it + 1);
    REQUIRE(it + 1 != it);
    REQUIRE(*(it + 1) == 2);

    it += 2;
    REQUIRE(*it == 3);
    it -= 1;
    REQUIRE(*it == 2);

    auto next = it.next();
    REQUIRE(*next == 3);
    auto prev = next.prev();
    REQUIRE(*prev == 2);

    auto last = values.end();
    --last;
    REQUIRE(*last == 4);
    auto before_last = last--;
    REQUIRE(*before_last == 4);
    REQUIRE(*last == 3);

    const vector<int> &const_values = values;
    auto const_it = const_values.begin();
    REQUIRE(*(const_it + 1) == 2);
    REQUIRE(const_it[1] == 2);
    REQUIRE((const_it + 2) - const_it == 2);
    REQUIRE(const_it < const_it + 1);
    auto const_next = const_it.next();
    REQUIRE(*const_next == 2);
}

TEST_CASE("forward iterator operations", "iterator")
{
    singly_linked_list<int> list(&LibAllocatorV, {1, 2, 3});
    auto it = list.begin();
    REQUIRE(*it == 1);
    auto next = it.next();
    REQUIRE(*next == 2);
    REQUIRE(next != it);
    REQUIRE(++it == next);
    auto old = it++;
    REQUIRE(*old == 2);
    REQUIRE(*it == 3);

    const singly_linked_list<int> &const_list = list;
    auto const_it = const_list.begin();
    REQUIRE(*const_it == 1);
    REQUIRE(*const_it.next() == 2);
}

TEST_CASE("bidirectional iterator operations", "iterator")
{
    linked_list<int> list(&LibAllocatorV, {1, 2, 3});
    auto it = list.begin();
    REQUIRE(*it == 1);
    auto second = it.next();
    REQUIRE(*second == 2);
    REQUIRE(second.prev() == it);

    auto third = second.next();
    REQUIRE(*third == 3);
    auto old_third = third--;
    REQUIRE(*old_third == 3);
    REQUIRE(*third == 2);
    ++third;
    REQUIRE(*third == 3);

    auto old_second = second--;
    REQUIRE(*old_second == 2);
    REQUIRE(second == it);
}

TEST_CASE("iterator helpers", "iterator")
{
    vector<int> values(&LibAllocatorV, {1, 2, 3, 4});
    REQUIRE(go_iterator(values.begin(), 0) == values.begin());
    REQUIRE(go_iterator(values.begin(), 2) == values.begin() + 2);
    REQUIRE(*go_iterator(values.begin(), 3) == 4);

    linked_list<int> linked(&LibAllocatorV, {1, 2, 3});
    auto linked_target = ++linked.begin();
    REQUIRE(previous_iterator(linked.begin(), linked_target) == linked.begin());
    REQUIRE(*previous_iterator(linked.begin(), linked_target) == 1);
    REQUIRE(next_iterator(linked.end(), linked.begin()) == ++linked.begin());

    singly_linked_list<int> single(&LibAllocatorV, {1, 2, 3});
    auto single_target = ++single.begin();
    REQUIRE(previous_iterator(single.begin(), single_target) == single.begin());
}
