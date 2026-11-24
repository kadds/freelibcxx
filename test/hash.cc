#include "freelibcxx/hash.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <cstring>

using namespace freelibcxx;

TEST_CASE("djb hash", "hash")
{
    REQUIRE(detail::djb_hash("") == 5381U);
    REQUIRE(detail::djb_hash("a") == 5381U * 33U + 'a');
    REQUIRE(detail::djb_hash("abc") == ((5381U * 33U + 'a') * 33U + 'b') * 33U + 'c');
    REQUIRE(detail::djb_hash("abc") != detail::djb_hash("abd"));
}

TEST_CASE("murmur hash 2 64", "hash")
{
    const char *text = "freelibcxx";
    const auto length = std::strlen(text);
    const size_t baseline = detail::murmur_hash2_64(text, length, 0);
    REQUIRE(detail::murmur_hash2_64(text, length, 0) == baseline);
    REQUIRE(detail::murmur_hash2_64(text, length - 1, 0) != baseline);
    REQUIRE(detail::murmur_hash2_64(text, length, 1) != baseline);
    REQUIRE(detail::murmur_hash2_64("abc", 3, 0) != detail::murmur_hash2_64("abd", 3, 0));

    // Embedded NUL bytes must participate in the hash.
    const char left[3] = {'a', '\0', 'b'};
    const char right[3] = {'a', '\0', 'c'};
    REQUIRE(detail::murmur_hash2_64(left, 3, 0) != detail::murmur_hash2_64(right, 3, 0));

    // Unaligned inputs are used by string hashing.
    char storage[16] = "0123456789abcde";
    REQUIRE(detail::murmur_hash2_64(storage + 1, 8, 0) != 0);
}

TEST_CASE("integer hashers", "hash")
{
    hasher<int> int_hash;
    hasher<unsigned int> uint_hash;
    hasher<long> long_hash;
    hasher<unsigned long> ulong_hash;

    const int value = -7;
    const size_t widened = static_cast<size_t>(value);
    REQUIRE(int_hash(value) == detail::murmur_hash2_64(&widened, sizeof(widened), 0));
    REQUIRE(int_hash(value) != int_hash(7));

    const unsigned int unsigned_value = 0xFFFF'0001U;
    const size_t unsigned_widened = unsigned_value;
    REQUIRE(uint_hash(unsigned_value) == detail::murmur_hash2_64(&unsigned_widened, sizeof(unsigned_widened), 0));

    const long long_value = 123456789;
    REQUIRE(long_hash(long_value) == detail::murmur_hash2_64(&long_value, sizeof(long_value), 0));
    REQUIRE(ulong_hash(static_cast<unsigned long>(long_value)) ==
            detail::murmur_hash2_64(&long_value, sizeof(long_value), 0));
}

TEST_CASE("murmur hash 3 128", "hash")
{
    uint64_t first[2]{};
    uint64_t second[2]{};
    detail::murmur_hash3_128("abcdef", 6, 0, first);
    detail::murmur_hash3_128("abcdef", 6, 0, second);
    REQUIRE(first[0] == second[0]);
    REQUIRE(first[1] == second[1]);

    uint64_t different[2]{};
    detail::murmur_hash3_128("abcdef", 6, 1, different);
    REQUIRE((first[0] != different[0] || first[1] != different[1]));

    uint64_t other[2]{};
    detail::murmur_hash3_128("abcdeg", 6, 0, other);
    REQUIRE((first[0] != other[0] || first[1] != other[1]));
}
