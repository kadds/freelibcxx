#include "catch2/internal/catch_run_context.hpp"
#include "common.hpp"
#include "freelibcxx/hash_map.hpp"
#include "freelibcxx/optional.hpp"
#include "freelibcxx/string.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <random>
#include <unordered_map>

using namespace freelibcxx;

namespace
{
class bounded_allocator : public Allocator
{
  public:
    explicit bounded_allocator(size_t maximum_request)
        : maximum_request_(maximum_request)
    {
    }

    void *allocate(size_t size, size_t) noexcept override
    {
        if (size > maximum_request_)
            return nullptr;
        largest_request_ = size > largest_request_ ? size : largest_request_;
        if (allocations_before_failure_ == 0)
        {
            allocations_before_failure_ = -1;
            return nullptr;
        }
        if (allocations_before_failure_ > 0)
            allocations_before_failure_--;
        return std::malloc(size);
    }

    void deallocate(void *pointer) noexcept override { std::free(pointer); }

    void fail_after(int successful_allocations) { allocations_before_failure_ = successful_allocations; }
    size_t largest_request() const { return largest_request_; }

  private:
    size_t maximum_request_;
    size_t largest_request_ = 0;
    int allocations_before_failure_ = -1;
};
} // namespace

TEST_CASE("create hashmap", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV);
    REQUIRE(map.size() == 0);
}

TEST_CASE("insert hashmap", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV);
    map.insert(1, 1);
    map.insert(2, -1);
    map.insert(3, 5);
    map.insert(4, 6);
    REQUIRE(map.size() == 4);
    optional<int> v;
    v = map.get(1);
    REQUIRE(v.has_value());
    REQUIRE(v.value() == 1);

    v = map.get(2);
    REQUIRE(v.has_value());
    REQUIRE(v.value() == -1);

    v = map.get(3);
    REQUIRE(v.has_value());
    REQUIRE(v.value() == 5);

    v = map.get(4);
    REQUIRE(v.has_value());
    REQUIRE(v.value() == 6);

    v = map.get(6);
    REQUIRE(!v.has_value());
}

TEST_CASE("remove hashmap", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV, {{1, 2}, {3, 4}, {5, 6}});
    map.remove(1);
    REQUIRE(!map.has(1));
    map.remove(5);
    REQUIRE(!map.has(5));
    map.remove(6);
    REQUIRE(map.has(3));
}

TEST_CASE("iterator hashmap", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV, {{1, 2}, {3, 4}, {5, 6}});
    std::unordered_map<int, int> m;
    for (int i = 1; i <= 6; i += 2)
    {
        m.insert(std::make_pair(i, i + 1));
    }

    SECTION("noconst")
    {
        for (auto &i : map)
        {
            REQUIRE(m[i.key] == i.value);
            i.value++;
        }
    }
    SECTION("const")
    {
        const auto map2 = map;
        for (const auto &i : map2)
        {
            REQUIRE(m[i.key] == i.value);
        }
    }
}

TEST_CASE("copy hashmap", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV, {{1, 2}, {3, 4}, {5, 6}});
    hash_map<int, int> map2(map);
    REQUIRE(map2.size() == 3);
    REQUIRE(map.size() == 3);
    map2.insert(std::move(4), std::move(0));
    map.insert(std::move(5), std::move(0)); // replaces the existing key

    REQUIRE(map.size() == 3);
    REQUIRE(map.get(5).value() == 0);
    REQUIRE(map2.size() == 4);
    REQUIRE(map2.has(4));
    REQUIRE(!map.has(4));
    map2 = map;
    REQUIRE(map2.size() == 3);
    REQUIRE(map2.has(5));
    REQUIRE(map2.get(5).value() == 0);
}

TEST_CASE("move hashmap", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV, {{1, 2}, {3, 4}, {5, 6}});
    hash_map<int, int> map2(std::move(map));
    REQUIRE(map2.size() == 3);
    REQUIRE(map.size() == 0);
    map2.insert(std::move(4), std::move(0));
    REQUIRE(map2.size() == 4);
    REQUIRE(map2.has(4));

    hash_map<int, int> map3(&LibAllocatorV, {{1, 2}});
    map3 = std::move(map2);
    REQUIRE(map3.size() == 4);
    REQUIRE(map3.has(4));
    REQUIRE(map2.size() == 0);
}

TEST_CASE("hashset", "hashmap")
{
    hash_set<int> map(&LibAllocatorV, {1, 2, 3});
    REQUIRE(map.has(1));
    REQUIRE(map.has(2));
    REQUIRE(map.has(3));
    REQUIRE(!map.has(4));
}

TEST_CASE("string key hashmap", "hashmap")
{
    hash_map<freelibcxx::string, int> map(&LibAllocatorV);
    std::unordered_map<std::string, int> m;
    std::mt19937_64 rng(Catch::rngSeed());

    for (int i = 0; i < 10; i++)
    {
        std::string ss;
        for (int j = 0; j < 100; j++)
        {
            ss += 'a' + rng() % 26;
        }

        int v = rng();
        m[ss] = v;
        map.insert(freelibcxx::string(&LibAllocatorV, ss.c_str(), ss.size()), v);
    }

    for (auto item : m)
    {
        auto val = map.get(const_string_view(item.first.c_str(), item.first.size()));
        REQUIRE(val.has_value());
        REQUIRE(val.value() == item.second);
    }
}
TEST_CASE("hashmap keeps keys unique", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV);
    map.insert(7, 1);
    map.insert(7, 2);
    REQUIRE(map.size() == 1);
    REQUIRE(map.key_count(7) == 1);
    REQUIRE(map.get(7).value() == 2);

    map.remove(7);
    REQUIRE(!map.has(7));
    REQUIRE(map.size() == 0);

    hash_set<int> set(&LibAllocatorV, {1, 1, 2, 2, 2});
    REQUIRE(set.size() == 2);
    REQUIRE(set.has(1));
    REQUIRE(set.has(2));
}

TEST_CASE("hashmap capacity constructor", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV, 128);
    REQUIRE(map.size() == 0);
    REQUIRE(map.capacity() >= 128);
}

TEST_CASE("hashmap const access", "hashmap")
{
    const hash_map<int, int> map(&LibAllocatorV, {{1, 10}, {2, 20}, {3, 30}});
    REQUIRE(map.size() == 3);
    REQUIRE(map.get(2).value() == 20);
    REQUIRE(map.has(3));
    REQUIRE(map.key_count(1) == 1);

    int sum = 0;
    for (const auto &entry : map)
    {
        sum += entry.value;
    }
    REQUIRE(sum == 60);
}

TEST_CASE("hashmap get_ref and get_ptr", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV);
    map.insert(4, 9);
    REQUIRE(map.get_ptr(4) != nullptr);
    REQUIRE(*map.get_ptr(4) == 9);
    REQUIRE(map.get_ref(4) != nullptr);
    REQUIRE(*map.get_ref(4) == 9);
    *map.get_ref(4) = 11;
    REQUIRE(map.get(4).value() == 11);

    const hash_map<int, int> &cmap = map;
    REQUIRE(cmap.get_ptr(4) != nullptr);
    REQUIRE(*cmap.get_ptr(4) == 11);
    REQUIRE(cmap.get_ref(4) != nullptr);
    REQUIRE(*cmap.get_ref(4) == 11);
}

TEST_CASE("hashmap detach and attach", "hashmap")
{
    hash_map<int, int> map(&LibAllocatorV);
    map.insert(1, 2);
    auto *node = map.detach(1);
    REQUIRE(node != nullptr);
    REQUIRE(map.size() == 0);
    REQUIRE(!map.has(1));
    REQUIRE(map.attach(node));
    REQUIRE(map.size() == 1);
    REQUIRE(map.get(1).value() == 2);
}

TEST_CASE("hashmap allocation failure is safe", "hashmap")
{
    NullAllocator allocator;
    hash_map<int, int> map(&allocator);
    auto invalid = map.insert(1, 2);
    REQUIRE(map.size() == 0);
    REQUIRE(invalid == map.end());
    REQUIRE(!map.has(1));
    REQUIRE(!map.get(1).has_value());
}

TEST_CASE("hashmap batch capacity includes the load factor for an empty map", "hashmap")
{
    hash_map<unsigned long, size_t> map(&LibAllocatorV);
    hash_map<unsigned long, size_t> small_map(&LibAllocatorV, 2);

    REQUIRE(map.capacity_for_count(6) == 16);
    REQUIRE(map.capacity_for_count(4096) == 8192);
    REQUIRE(small_map.capacity_for_count(7) == 16);
}

TEST_CASE("hashmap segmented buckets fit the kernel allocation limit", "hashmap")
{
    bounded_allocator allocator(4096);
    hash_map<unsigned long, size_t> map(&allocator);

    for (size_t i = 0; i < 4096; i++)
    {
        const auto inserted = map.insert(static_cast<unsigned long>(i + 1), i * 3);
        REQUIRE(inserted != map.end());
    }

    REQUIRE(map.size() == 4096);
    REQUIRE(map.capacity() >= 4096);
    REQUIRE(allocator.largest_request() <= 4096);
    for (size_t i = 0; i < 4096; i++)
        REQUIRE(map.get(static_cast<unsigned long>(i + 1)).value() == i * 3);
}

TEST_CASE("hashmap segment allocation failure preserves the old table", "hashmap")
{
    bounded_allocator allocator(4096);
    hash_map<unsigned long, size_t> map(&allocator, 512);
    for (size_t i = 0; i < 383; i++)
        REQUIRE(map.insert(static_cast<unsigned long>(i + 1), i * 3) != map.end());

    REQUIRE(map.capacity() == 512);
    allocator.fail_after(2); // Pointer table and first new segment succeed; the second segment fails.
    REQUIRE(map.insert(10'000UL, 30'000) == map.end());
    REQUIRE(map.size() == 383);
    REQUIRE(map.capacity() == 512);
    for (size_t i = 0; i < 383; i++)
        REQUIRE(map.get(static_cast<unsigned long>(i + 1)).value() == i * 3);

    REQUIRE(map.insert(10'000UL, 30'000) != map.end());
    REQUIRE(map.size() == 384);
    REQUIRE(map.get(10'000UL).value() == 30'000);
}
