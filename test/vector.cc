#include "freelibcxx/vector.hpp"
#include "common.hpp"
#include "freelibcxx/string.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace freelibcxx;

TEST_CASE("empty vector", "vector")
{
    vector<int> vec(&LibAllocatorV);
    REQUIRE(vec.size() == 0);
    REQUIRE(vec.capacity() == 0);
    REQUIRE(vec.empty());
}

TEST_CASE("insert vector", "vector")
{
    SECTION("push")
    {
        vector<int> vec(&LibAllocatorV);
        vec.push_back(2);
        vec.push_front(3);
        vec.push_back(1); // 3 2 1
        REQUIRE(vec.size() == 3);
        REQUIRE(vec[0] == 3);
        REQUIRE(vec[1] == 2);
        REQUIRE(vec[2] == 1);
    }
    SECTION("insert")
    {
        vector<int> vec(&LibAllocatorV, {1, 2, 3});
        vec.insert(++vec.begin(), -1);
        vec.insert(vec.end(), -2);
        REQUIRE(vec.size() == 5);
        REQUIRE(vec[0] == 1);
        REQUIRE(vec[1] == -1);
        REQUIRE(vec[2] == 2);
        REQUIRE(vec[3] == 3);
        REQUIRE(vec[4] == -2);
    }
}

TEST_CASE("remove element in vector", "vector")
{
    vector<int> vec(&LibAllocatorV, {1, 2, 3});
    vec.remove_at(2); // 1 2
    REQUIRE(vec.size() == 2);
    REQUIRE(vec[1] == 2);
    vec.remove_at(0); // 2
    REQUIRE(vec.size() == 1);
    REQUIRE(vec[0] == 2);
    vec.remove_at(0);
    REQUIRE(vec.size() == 0);

    SECTION("range")
    {
        vector<int> vec(&LibAllocatorV, {1, 2, 3, 4, 5});
        vec.remove_n_at(1, 2);
        REQUIRE(vec.size() == 3);
        REQUIRE(vec[1] == 4);
    }
}

TEST_CASE("resize vector", "vector")
{
    vector<int> vec(&LibAllocatorV, {1, 2, 3});
    vec.resize(4, -1);
    REQUIRE(vec.size() == 4);
    REQUIRE(vec[3] == -1);
    vec.resize(2, 0);
    REQUIRE(vec.size() == 2);
    REQUIRE(vec[1] == 2);
}

TEST_CASE("iterator vector", "vector")
{
    SECTION("noconst")
    {
        vector<int> vec(&LibAllocatorV, {1, 2, 3});
        int j = 1;
        for (auto &i : vec)
        {
            REQUIRE(i == j);
            i = j + 1;
            j++;
        }
    }
    SECTION("const")
    {
        const vector<int> vec(&LibAllocatorV, {1, 2, 3});
        int j = 1;
        for (auto &i : vec)
        {
            REQUIRE(i == j);
            j++;
        }
    }
}

TEST_CASE("copy vector", "vector")
{
    vector<int> vec(&LibAllocatorV, {1, 2, 3});
    vector<int> vec2 = vec;
    REQUIRE(vec.size() == 3);
    REQUIRE(vec2.size() == 3);
    REQUIRE(vec2[0] == 1);

    vec2.push_back(4);
    vec.push_back(5);
    REQUIRE(vec2.size() == 4);
    REQUIRE(vec2[3] == 4);
    vec2 = vec;
    REQUIRE(vec2.size() == 4);
    REQUIRE(vec2[3] == 5);
}

TEST_CASE("expand vector", "vector")
{
    vector<int> vec(&LibAllocatorV);
    vec.ensure(10000);
    for (int i = 0; i < 10000; i++)
    {
        vec.push_back(i);
    }
    vec.truncate(400);
    REQUIRE(vec.size() == 400);
    vec.expand(402, 1);
    REQUIRE(vec.size() == 402);
    REQUIRE(vec[401] == 1);
    vec.shrink(vec.size());
    REQUIRE(vec.capacity() == 402);
}

TEST_CASE("move vector", "vector")
{
    vector<int> vec(&LibAllocatorV, {1, 2, 3});
    auto d0 = vec.data();
    vector<int> vec2 = std::move(vec);
    auto d1 = vec2.data();
    REQUIRE(vec2.size() == 3);
    REQUIRE(vec.size() == 0);
    REQUIRE(d0 == d1);
    vec2.push_back(4);

    vector<int> vec3(&LibAllocatorV, {4, 5});
    vec3 = std::move(vec2);

    REQUIRE(vec3.size() == 4);
    REQUIRE(vec3[3] == 4);
    REQUIRE(vec2.size() == 0);
}

TEST_CASE("object vector", "vector")
{
    vector<Int> vec(&LibAllocatorV, {1, 2, 3});
    vec.push_back(4, 6);
    vec.insert_at(0, 0, 0);
    vec.ensure(10);
    vec.remove_at(1);
    REQUIRE(vec[3] == Int(4, 6));

    SECTION("string")
    {
        const char *s = "123456789012345678901234567890";
        vector<string> vec(&LibAllocatorV);
        for (int j = 0; j < 26; j++)
        {
            vec.push_back(&LibAllocatorV, s, j);
        }
        vec.insert_at(1, string(&LibAllocatorV, s, 27));
        REQUIRE(vec.back() == const_string_view(s, 25));
        REQUIRE(vec[1] == const_string_view(s, 27));
    }
}

TEST_CASE("insert at end keeps the last element", "vector")
{
    vector<Int> vec(&LibAllocatorV);
    vec.push_back(1);
    vec.push_back(2);
    vec.insert(vec.end(), 3);
    REQUIRE(vec.size() == 3);
    REQUIRE(vec[0] == Int(1));
    REQUIRE(vec[1] == Int(2));
    REQUIRE(vec[2] == Int(3));

    vector<string> strings(&LibAllocatorV);
    strings.push_back(&LibAllocatorV, "alpha");
    strings.push_back(&LibAllocatorV, "beta");
    strings.insert(strings.end(), string(&LibAllocatorV, "gamma"));
    REQUIRE(strings.size() == 3);
    REQUIRE(strings[1] == "beta");
    REQUIRE(strings[2] == "gamma");
}

TEST_CASE("remove_n_at destroys the right tails", "vector")
{
    // Int's move assignment is not noexcept, so remove_n_at uses the copy
    // path.  The old implementation destroyed the same tail object n times.
    vector<Int> vec(&LibAllocatorV, {0, 1, 2, 3, 4});
    vec.remove_n_at(1, 2);
    REQUIRE(vec.size() == 3);
    REQUIRE(vec[0] == Int(0));
    REQUIRE(vec[1] == Int(3));
    REQUIRE(vec[2] == Int(4));
}

TEST_CASE("shrink never drops live elements", "vector")
{
    vector<Int> vec(&LibAllocatorV);
    for (int i = 0; i < 10; i++)
        vec.push_back(i);

    vec.shrink(1); // smaller than size(): ignored
    REQUIRE(vec.size() == 10);
    REQUIRE(vec[9] == Int(9));

    vec.shrink(vec.size()); // exact size still shrinks the capacity
    REQUIRE(vec.size() == 10);
    REQUIRE(vec.capacity() == 10);
}

TEST_CASE("remove an iterator range", "vector")
{
    vector<int> vec(&LibAllocatorV, {1, 2, 3, 4, 5});
    auto next = vec.remove(vec.begin() + 1, vec.begin() + 3);
    REQUIRE(vec.size() == 3);
    REQUIRE(vec[0] == 1);
    REQUIRE(vec[1] == 4);
    REQUIRE(vec[2] == 5);
    REQUIRE(*next == 4);
}

TEST_CASE("allocation failure leaves the vector usable", "vector")
{
    NullAllocator allocator;
    vector<int> vec(&allocator);
    auto invalid = vec.push_back(1);
    REQUIRE(vec.size() == 0);
    REQUIRE(invalid == vec.end());

    vector<Int> objects(&allocator, {1, 2, 3});
    REQUIRE(objects.size() == 0);
    REQUIRE(objects.empty());
}
