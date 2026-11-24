#include "freelibcxx/bit_set.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace freelibcxx;

TEST_CASE("create bitset", "bitset")
{
    bit_set s(&LibAllocatorV, 128);
    REQUIRE(s.count() == 128);
    bit_set_inplace<512> v;
    REQUIRE(v.count() == 512);
}

TEST_CASE("set/clean biset", "bitset")
{
    bit_set_inplace<1024> s;
    s.reset_bit(2);
    for (int i = 0; i < 1023; i++)
    {
        s.set_bit(i);
    }
    s.reset_bit(513);

    REQUIRE(s[0]);
    REQUIRE(s[2]);
    REQUIRE(s[3]);
    REQUIRE(!s[513]);
    REQUIRE(s[1022]);
    REQUIRE(!s[1023]);

    s.set_bit(513);
    REQUIRE(s[513]);

    s.xor_bit(513, 0);
    REQUIRE(s[513]);
    REQUIRE(s[512]);

    s.xor_bit(513, 1);
    REQUIRE(!s[513]);
    REQUIRE(s[512]);
}

TEST_CASE("set/clean all bitset", "bitset")
{
    bit_set_inplace<1024> s;
    s.set_all();
    REQUIRE(s[0]);
    REQUIRE(s[1021]);
    REQUIRE(s[64]);
    REQUIRE(s[32]);
    REQUIRE(s[1023]);

    s.reset_all();
    REQUIRE(!s[0]);
    REQUIRE(!s[1023]);

    s.set_all(3, 1021);
    REQUIRE(!s[0]);
    REQUIRE(!s[2]);
    REQUIRE(s[3]);
    REQUIRE(s[1023]);

    s.reset_all(64, 1024 - 64);

    REQUIRE(s[63]);
    REQUIRE(s[3]);
    REQUIRE(!s[64]);
    REQUIRE(!s[1019]);
    REQUIRE(!s[1023]);
}

TEST_CASE("scan bitset", "bitset")
{
    bit_set_inplace<128> s;
    s.set_bit(8);
    s.set_bit(9);
    REQUIRE(s.scan_zero() == 0);
    REQUIRE(s.scan_lead() == 8);
    REQUIRE(s.scan_zero(2, 8) == 2);
    REQUIRE(s.scan_lead(8, 10) == 8);
    REQUIRE(s.scan_lead(9, 10) == 9);

    s.set_bit(0);
    REQUIRE(s.scan_zero() == 1);
    REQUIRE(s.scan_zero(1, 5) == 1);

    s.set_all(0, 64);
    REQUIRE(s.scan_zero() == 64);
    REQUIRE(s.scan_zero(31, 64) == 64);
}

TEST_CASE("bitset ranges inside one word", "bitset")
{
    bit_set_inplace<64> bits;
    bits.set_all(3, 4);
    REQUIRE(!bits[0]);
    REQUIRE(!bits[2]);
    REQUIRE(bits[3]);
    REQUIRE(bits[6]);
    REQUIRE(!bits[7]);
    REQUIRE(!bits[63]);

    bits.reset_all(3, 4);
    REQUIRE(!bits[3]);
    REQUIRE(!bits[6]);

    bits.set_all(0, 4);
    REQUIRE(bits[0]);
    REQUIRE(bits[3]);
    REQUIRE(!bits[4]);
}

TEST_CASE("bitset ranges across words", "bitset")
{
    bit_set_inplace<128> bits;
    bits.set_all(60, 10);
    for (size_t i = 0; i < 60; i++)
        REQUIRE(!bits[i]);
    for (size_t i = 60; i < 70; i++)
        REQUIRE(bits[i]);
    for (size_t i = 70; i < 128; i++)
        REQUIRE(!bits[i]);

    bits.reset_all(62, 6);
    for (size_t i = 60; i < 70; i++)
        REQUIRE(bits[i] == (i < 62 || i >= 68));
}

TEST_CASE("bitset scan respects the requested range", "bitset")
{
    bit_set_inplace<128> bits;
    bits.set_bit(8);
    REQUIRE(bits.scan_lead(0, 4) == bit_set_npos);
    REQUIRE(bits.scan_zero(0, 4) == 0);
    REQUIRE(bits.scan_lead(8, 10) == 8);
    REQUIRE(bits.scan_zero(0, 8) == 0);

    bits.set_all();
    REQUIRE(bits.scan_zero() == bit_set_npos);
}

TEST_CASE("bitset set_to masks high bits", "bitset")
{
    bit_set_inplace<8> small;
    small.set_to(0xFF);
    REQUIRE(small.scan_zero() == bit_set_npos);
    for (size_t i = 0; i < 8; i++)
        REQUIRE(small[i]);

    bit_set_inplace<128> large;
    large.set_all();
    large.set_to(1);
    REQUIRE(large[0]);
    REQUIRE(!large[1]);
    REQUIRE(!large[64]);
    REQUIRE(!large[127]);
}

TEST_CASE("dynamic bitset with non word sized counts", "bitset")
{
    bit_set small(&LibAllocatorV, 32);
    REQUIRE(small.count() == 32);
    REQUIRE(small.scan_zero() == 0);
    small.set_bit(31);
    REQUIRE(small[31]);
    REQUIRE(small.scan_lead() == 31);

    small.set_all();
    REQUIRE(small.scan_zero() == bit_set_npos);

    small.reset_all(7, 8);
    REQUIRE(small.scan_zero() == 7);
    REQUIRE(!small[7]);
    REQUIRE(!small[14]);
    REQUIRE(small[15]);

    bit_set odd(&LibAllocatorV, 100);
    REQUIRE(odd.count() == 100);
    REQUIRE(odd.scan_zero() == 0);
    odd.set_bit(99);
    REQUIRE(odd[99]);
    odd.set_all();
    REQUIRE(odd.scan_zero() == bit_set_npos);
    odd.reset_all(0, 100);
    REQUIRE(odd.scan_lead() == bit_set_npos);
}

TEST_CASE("dynamic bitset is zero initialized", "bitset")
{
    bit_set bits(&LibAllocatorV, 64);
    REQUIRE(!bits[0]);
    REQUIRE(!bits[63]);
    REQUIRE(bits.scan_zero() == 0);
    REQUIRE(bits.scan_lead() == bit_set_npos);
}
