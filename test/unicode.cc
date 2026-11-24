#include "freelibcxx/unicode.hpp"
#include "common.hpp"
#include "freelibcxx/span.hpp"
#include "freelibcxx/string.hpp"
#include <catch2/catch_test_macros.hpp>
#include <codecvt>
#include <locale>

using namespace freelibcxx;

TEST_CASE("utf8 to unicode", "unicode")
{
    std::vector<const char *> vec{"a", "是", "안", "體", "ほ", "\n", "\1"};
    for (auto &chars : vec)
    {
        auto unicode = utf8_to_unicode(span<const char>(chars, strlen(chars)));
        std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> conv;
        auto ret = conv.from_bytes(chars);
        REQUIRE(unicode.has_value());
        REQUIRE(ret.size() == 1);
        unsigned int val = ret[0];
        REQUIRE(unicode.value() == val);
    }
}

TEST_CASE("unicode to utf8", "unicode")
{
    std::vector<char32_t> vec{0x1, 32, 128, 256, 257, 511, 512, 0x7FF, 0x800, 0xFFFF, 0x1'0000, 0x10'FFFF};
    char buf[5];

    for (auto codepoint : vec)
    {
        span<char> span(buf, 5);
        auto utf8 = unicode_to_utf8(codepoint, span);
        REQUIRE(utf8.has_value());
        auto utf8val = utf8.value();

        std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> conv;
        auto ret = conv.to_bytes(codepoint);
        REQUIRE(ret.size() == utf8val.size());
        REQUIRE(strncmp(ret.data(), utf8val.get(), ret.size()) == 0);
    }
}
TEST_CASE("utf8 rejects malformed input", "unicode")
{
    const char continuation[2] = {static_cast<char>(0x80), static_cast<char>(0x80)};
    REQUIRE(!utf8_to_unicode(span<const char>(continuation, 2)).has_value());

    const char overlong[2] = {static_cast<char>(0xC0), static_cast<char>(0x80)};
    REQUIRE(!utf8_to_unicode(span<const char>(overlong, 2)).has_value());

    const char surrogate[3] = {static_cast<char>(0xED), static_cast<char>(0xA0), static_cast<char>(0x80)};
    REQUIRE(!utf8_to_unicode(span<const char>(surrogate, 3)).has_value());

    const char too_large[4] = {static_cast<char>(0xF4), static_cast<char>(0x90), static_cast<char>(0x80),
                               static_cast<char>(0x80)}; // U+110000
    REQUIRE(!utf8_to_unicode(span<const char>(too_large, 4)).has_value());

    span<const char> empty;
    REQUIRE(!utf8_to_unicode(empty).has_value());

    const char truncated[2] = {static_cast<char>(0xE6), static_cast<char>(0x98)};
    REQUIRE(!utf8_to_unicode(span<const char>(truncated, 2)).has_value());

    char output[4];
    REQUIRE(!unicode_to_utf8(0xD800, span<char>(output, sizeof(output))).has_value());
    REQUIRE(!unicode_to_utf8(0x110000, span<char>(output, sizeof(output))).has_value());
}

TEST_CASE("advance utf8 returns whole code points", "unicode")
{
    const char *text = "a\xE6\x98\xAF"
                       "b"; // 'a', U+662F, 'b'
    span<const char> stream(text, strlen(text));

    auto first = advance_utf8(stream);
    REQUIRE(first.has_value());
    REQUIRE(first->size() == 1);
    REQUIRE((*first)[0] == 'a');

    auto second = advance_utf8(stream);
    REQUIRE(second.has_value());
    REQUIRE(second->size() == 3);
    REQUIRE((*second)[0] == static_cast<char>(0xE6));

    auto third = advance_utf8(stream);
    REQUIRE(third.has_value());
    REQUIRE(third->size() == 1);
    REQUIRE((*third)[0] == 'b');

    REQUIRE(stream.size() == 0);
    REQUIRE(!advance_utf8(stream).has_value());
}
