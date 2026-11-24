#include "freelibcxx/formatter.hpp"
#include "common.hpp"
#include "freelibcxx/string.hpp"
#include <catch2/catch_test_macros.hpp>
#include <limits>
using namespace freelibcxx;

static_assert(format_detail::valid_literal<int>("{:08x}", 6));
static_assert(!format_detail::valid_literal<int>("{:65x}", 6));
static_assert(!format_detail::valid_literal<const char *>("{:d}", 4));

TEST_CASE("format int", "formatter")
{
    string ss(&LibAllocatorV);
    // uint
    ss << 123U;
    REQUIRE(ss == "123");
    ss.clear();

    // int
    ss << -1958;
    REQUIRE(ss == "-1958");
    ss.clear();

    // int64
    ss << -12345678901234567;
    REQUIRE(ss == "-12345678901234567");
    ss.clear();

    // uint64
    ss << 12345678901234567UL;
    REQUIRE(ss == "12345678901234567");
    ss.clear();

    // int overflow
    ss << 2'147'483'647;
    REQUIRE(ss == "2147483647");
    ss.clear();
    ss << -2'147'483'648;
    REQUIRE(ss == "-2147483648");
    ss.clear();
}

TEST_CASE("from int", "formatter")
{
    const_string_view ss;
    ss = {"123"};
    REQUIRE(ss.to_int().value_or(0) == 123);

    ss = {"-123"};
    REQUIRE(ss.to_int().value_or(0) == -123);

    ss = {"-123"};
    REQUIRE(ss.to_uint().value_or(0) == 0);

    ss = {"-123456789012345678"};
    REQUIRE(ss.to_int64().value_or(0) == -123456789012345678);

    ss = {"1 02"};
    REQUIRE(ss.to_int64().value_or(0) == 0);

    ss = {"--4"};
    REQUIRE(ss.to_int64().value_or(0) == 0);

    ss = {"+1"};
    REQUIRE(ss.to_int64().value_or(0) == 1);

    ss = {"0"};
    REQUIRE(ss.to_int64().value_or(1) == 0);

    ss = {"-0"};
    REQUIRE(ss.to_int64().value_or(1) == 0);

    ss = {"a"};
    REQUIRE(ss.to_int64().value_or(0) == 0);

    ss = {"123456788901"};
    REQUIRE(ss.to_int().value_or(0) == 0);

    ss = {"-2147483648"};
    REQUIRE(ss.to_int().value_or(0) == -2147483648);

    ss = {"2147483648"};
    REQUIRE(ss.to_int().value_or(0) == 0);

    ss = {"2147483647"};
    REQUIRE(ss.to_int().value_or(0) == 2147483647);
}

TEST_CASE("format hex", "formatter")
{
    string ss(&LibAllocatorV);
    ss.from_int64(9, 16);
    REQUIRE(ss == "9");
    ss.clear();

    ss.from_int64(10, 16);
    REQUIRE(ss == "a");
    ss.clear();

    ss.from_int64(254, 16);
    REQUIRE(ss == "fe");
    ss.clear();

    ss.from_uint(257, 16);
    REQUIRE(ss == "101");
    ss.clear();
}

TEST_CASE("from hex", "formatter")
{
    const_string_view ss;
    ss = {"f"};
    REQUIRE(ss.to_int(16).value_or(0) == 15);

    ss = {"fe"};
    REQUIRE(ss.to_int(16).value_or(0) == 254);

    ss = {"FE"};
    REQUIRE(ss.to_int(16).value_or(0) == 254);

    ss = {"101"};
    REQUIRE(ss.to_int(16).value_or(0) == 257);

    // invalid input
    ss = {"fg"};
    REQUIRE(ss.to_int(16).value_or(0) == 0);
}

TEST_CASE("bounded brace formatter", "formatter")
{
    char buffer[64]{};
    auto result = format_to(span<char>(buffer, sizeof(buffer) - 1), "{} {:08x}", -7, 0xabU);

    REQUIRE(result.error == format_error::none);
    REQUIRE_FALSE(result.truncated);
    buffer[result.written] = '\0';
    REQUIRE(std::string_view(buffer) == "-7 000000ab");
}

TEST_CASE("bounded brace formatter escapes and truncates", "formatter")
{
    char buffer[8]{};
    auto result = format_to(span<char>(buffer, sizeof(buffer) - 2), "{{{}}}", "hello");

    REQUIRE(result.error == format_error::none);
    REQUIRE(result.truncated);
    buffer[result.written] = '\0';
    REQUIRE(std::string_view(buffer) == "{hello");
}

TEST_CASE("bounded brace formatter stops char arrays at their terminator", "formatter")
{
    char value[32] = "hello";
    char buffer[64]{};
    auto result = format_to(span<char>(buffer, sizeof(buffer) - 1), "{}", value);

    REQUIRE(result.error == format_error::none);
    REQUIRE_FALSE(result.truncated);
    buffer[result.written] = '\0';
    REQUIRE(std::string_view(buffer) == "hello");
}

TEST_CASE("bounded brace formatter formats decimal hex and pointers", "formatter")
{
    char buffer[96]{};
    auto result = format_to(span<char>(buffer, sizeof(buffer) - 1), "{:d} {:x} {:X} {:p}", -42, 0xabU, 0xabU,
                            static_cast<void *>(buffer));

    REQUIRE(result.error == format_error::none);
    REQUIRE_FALSE(result.truncated);
    buffer[result.written] = '\0';
    const std::string_view rendered(buffer);
    REQUIRE(rendered.starts_with("-42 ab AB 0x"));
}

TEST_CASE("integer to string exact fit", "formatter")
{
    char buffer[8];
    auto positive = int642str(span<char>(buffer, 3), 123, 10);
    REQUIRE(positive.has_value());
    REQUIRE(*positive == 3);
    REQUIRE(const_string_view(buffer, 3) == "123");

    auto negative = int642str(span<char>(buffer, 4), -123, 10);
    REQUIRE(negative.has_value());
    REQUIRE(*negative == 4);
    REQUIRE(const_string_view(buffer, 4) == "-123");

    auto unsigned_exact = uint642str(span<char>(buffer, 3), 999, 10);
    REQUIRE(unsigned_exact.has_value());
    REQUIRE(*unsigned_exact == 3);
    REQUIRE(const_string_view(buffer, 3) == "999");

    auto too_small = int642str(span<char>(buffer, 3), 1000, 10);
    REQUIRE(!too_small.has_value());
}

TEST_CASE("bounded formatter large integers", "formatter")
{
    char buffer[96]{};

    auto big = format_to(span<char>(buffer, sizeof(buffer) - 1), "{}", 100000000000000000LL);
    REQUIRE(big.error == format_error::none);
    REQUIRE(big.written == 18);
    REQUIRE(const_string_view(buffer, big.written) == "100000000000000000");

    char min_buffer[96]{};
    auto smallest =
        format_to(span<char>(min_buffer, sizeof(min_buffer) - 1), "{}", std::numeric_limits<int64_t>::min());
    REQUIRE(smallest.error == format_error::none);
    REQUIRE(smallest.written == 20);
    REQUIRE(const_string_view(min_buffer, smallest.written) == "-9223372036854775808");

    char max_buffer[96]{};
    auto largest =
        format_to(span<char>(max_buffer, sizeof(max_buffer) - 1), "{}", std::numeric_limits<uint64_t>::max());
    REQUIRE(largest.error == format_error::none);
    REQUIRE(largest.written == 20);
    REQUIRE(const_string_view(max_buffer, largest.written) == "18446744073709551615");
}

TEST_CASE("bounded formatter pads after the sign", "formatter")
{
    char buffer[32]{};
    auto result = format_to(span<char>(buffer, sizeof(buffer) - 1), "{:06d}", -42);
    REQUIRE(result.error == format_error::none);
    REQUIRE(const_string_view(buffer, result.written) == "-00042");

    char positive[32]{};
    auto positive_result = format_to(span<char>(positive, sizeof(positive) - 1), "{:06d}", 42);
    REQUIRE(positive_result.error == format_error::none);
    REQUIRE(const_string_view(positive, positive_result.written) == "000042");
}

TEST_CASE("integer parser validates the digit for the base", "formatter")
{
    const_string_view two("8");
    const_string_view eight("9");
    const_string_view minus("-");
    REQUIRE(!two.to_int64(2).has_value());
    REQUIRE(!eight.to_int64(8).has_value());
    REQUIRE(!two.to_uint64(2).has_value());
    REQUIRE(!minus.to_int64().has_value());
    REQUIRE(!minus.to_uint64().has_value());
}
