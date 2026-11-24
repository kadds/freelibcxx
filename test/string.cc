#include "freelibcxx/string.hpp"
#include "catch2/internal/catch_run_context.hpp"
#include "common.hpp"
#include "freelibcxx/hash_map.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>

using namespace freelibcxx;

TEST_CASE("empty string", "string")
{
    string ss(&LibAllocatorV);
    REQUIRE(ss.size() == 0);
    REQUIRE(strcmp(ss.data(), "") == 0);
    REQUIRE(ss == "");
}

TEST_CASE("sso string", "string")
{
    string ss(&LibAllocatorV, "hi");
    REQUIRE(ss.size() == 2);
    REQUIRE(strcmp("hi", ss.data()) == 0);

    // readonly string
    string ss2 = string::from_cstr("hi");
    REQUIRE(ss2.size() == 2);
    REQUIRE(strcmp("hi", ss2.cdata()) == 0);
}

TEST_CASE("append to string", "string")
{
    string ss(&LibAllocatorV);
    ss += "base1234567890";
    REQUIRE(ss.size() == 14);
    ss += "abcdefghi";
    REQUIRE(ss.size() == 23);
    ss += "jkl";
    REQUIRE(ss.size() == 26);
    REQUIRE(ss == "base1234567890abcdefghijkl");
    string ss2(&LibAllocatorV, "base");
    ss2 += "123098";
    REQUIRE(ss2 == "base123098");
    ss2 += '1';
    REQUIRE(ss2 == "base1230981");

    ss2.insert_at(2, "u", 1);
    REQUIRE(ss2 == "bause1230981");

    ss2.insert_at(12, "uv", 2);
    REQUIRE(ss2 == "bause1230981uv");
}

TEST_CASE("copy string", "string")
{
    // no shared copy
    string ss(&LibAllocatorV, "hi");
    string ss2 = ss;
    REQUIRE(ss == ss2);
    ss2 += "tt";
    string ss3 = ss2;
    REQUIRE(ss3 == "hitt");
    REQUIRE(ss2 == ss3);
    REQUIRE(ss != ss2);
}

TEST_CASE("move string", "string")
{
    string ss = string(&LibAllocatorV, "hi");
    string ss2 = std::move(ss);
    REQUIRE(ss2 == "hi");
    REQUIRE(ss == "");
}

TEST_CASE("remove char from string", "string")
{
    string ss(&LibAllocatorV, "abcdefghi0123456789");
    ss += "01234567";
    ss.remove_at(1, 3);
    REQUIRE(ss == "adefghi012345678901234567");
    ss.remove_at(18, 23);
    REQUIRE(ss == "adefghi0123456789067");
    REQUIRE(ss.pop_back() == '7');
    REQUIRE(ss == "adefghi012345678906");
    REQUIRE(ss.pop_front() == 'a');
    REQUIRE(ss == "defghi012345678906");
}

TEST_CASE("iterator of string", "string")
{
    const char *ch = "abcdefg";
    SECTION("noconst")
    {
        string ss(&LibAllocatorV, ch);
        int j = 0;
        for (auto &i : ss)
        {
            REQUIRE(i == ch[j]);
            j++;
        }
    }
    SECTION("const")
    {
        const string ss(&LibAllocatorV, ch);
        int j = 0;
        for (const auto &i : ss)
        {
            REQUIRE(i == ch[j]);
            j++;
        }
    }
    const char *ch2 = "abcdefghijklmnopqrstuvw";
    SECTION("nosso")
    {
        const string ss(&LibAllocatorV, ch2);
        int j = 0;
        for (const auto &i : ss)
        {
            REQUIRE(i == ch2[j]);
            j++;
        }
    }
}

TEST_CASE("create string_view from string", "string")
{
    const char *test = "tri";
    string ss(&LibAllocatorV, "string");
    auto view = ss.view().substr(1, 3);
    SECTION("iterator")
    {
        int j = 0;
        for (auto &i : view)
        {
            REQUIRE(i == test[j]);
            j++;
        }
    }
}

TEST_CASE("split string_view", "string")
{
    SECTION("normal")
    {
        const_string_view view("abc,def,gh,i,");
        auto rets = view.split(',', &LibAllocatorV);
        REQUIRE(rets.size() == 5);
        REQUIRE(rets[0] == "abc");
        REQUIRE(rets[1] == "def");
        REQUIRE(rets[2] == "gh");
        REQUIRE(rets[3] == "i");
        REQUIRE(rets[4] == "");
    }

    SECTION("empty")
    {
        const_string_view view(",");
        auto rets = view.split(',', &LibAllocatorV);
        REQUIRE(rets.size() == 2);
    }

    SECTION("single")
    {
        const_string_view view(" ");
        auto rets = view.split(',', &LibAllocatorV);
        REQUIRE(rets.size() == 1);
        REQUIRE(rets[0] == " ");
    }
}

TEST_CASE("split n string_view", "string")
{
    SECTION("normal")
    {
        const_string_view view("abc,def,gh,i,");
        const_string_view views[4];
        auto cnt = view.split_n<4>(',', views);
        REQUIRE(cnt == 4);
        REQUIRE(views[3] == "i,");
    }

    SECTION("last field keeps the remainder")
    {
        const_string_view view("a=b=c");
        const_string_view views[2];
        auto cnt = view.split_n<2>('=', views);
        REQUIRE(cnt == 2);
        REQUIRE(views[0] == "a");
        REQUIRE(views[1] == "b=c");
    }

    SECTION("no separator")
    {
        const_string_view view("flag");
        const_string_view views[2];
        auto cnt = view.split_n<2>('=', views);
        REQUIRE(cnt == 1);
        REQUIRE(views[0] == "flag");
    }

    SECTION("trailing separator does not add a field")
    {
        const_string_view view("a,b");
        const_string_view views[8];
        auto cnt = view.split_n<8>(',', views);
        REQUIRE(cnt == 2);
        REQUIRE(views[0] == "a");
        REQUIRE(views[1] == "b");
    }

    SECTION("empty list")
    {
        const_string_view view(",,,");
        const_string_view views[4];
        auto cnt = view.split_n<4>(',', views);
        REQUIRE(cnt == 4);
        REQUIRE(views[3] == "");
        REQUIRE(views[2] == "");
    }

    SECTION("empty string")
    {
        const_string_view view("");
        const_string_view views[4];
        auto cnt = view.split_n<4>(',', views);
        REQUIRE(cnt == 0);
    }
}

TEST_CASE("find string", "string")
{
    SECTION("find")
    {
        const_string_view view("hello \0\1world", 13);
        REQUIRE(view.find('o') == view.begin() + 4);
        REQUIRE(view.find('a') == view.end());
        REQUIRE(view.rfind('o') == view.begin() + 9);
    }

    SECTION("findstr")
    {
        const_string_view view("it's freelibcxx in freestanding, \0review it\5", 44);

        REQUIRE(view.find_substr("lo w") == view.end());

        REQUIRE(view.find_substr("i") == view.begin());
        REQUIRE(view.find_substr("'s") == view.begin() + 2);

        REQUIRE(view.find_substr("freelibcxx") == view.begin() + 5);

        REQUIRE(view.find_substr("freestanding,") == view.begin() + 19);
        REQUIRE(view.find_substr("freestandivg,") == view.end());
        REQUIRE(view.find_substr("it's freelibcxx in free") == view.begin());
        REQUIRE(view.find_substr("revi") == view.begin() + 34);
        REQUIRE(view.find_substr("review it") == view.begin() + 34);

        // rfind
        REQUIRE(view.rfind_substr("review it") == view.begin() + 34);
        REQUIRE(view.rfind_substr("revi") == view.begin() + 34);
        REQUIRE(view.rfind_substr("it's freelibcxx in free") == view.begin());
        REQUIRE(view.rfind_substr("freestandivg,") == view.end());
        REQUIRE(view.rfind_substr("'s") == view.begin() + 2);
        REQUIRE(view.rfind_substr("i") == view.end() - 3);
        REQUIRE(view.rfind_substr("it") == view.begin() + 41);
    }
}

TEST_CASE("replace string", "string")
{
    SECTION("normal")
    {
        string view(&LibAllocatorV, "it's {}, which is {}{} {}");
        string ret = view.replace_n("{}", "abc", 3);
        REQUIRE(ret == "it's abc, which is abcabc {}");
    }
    SECTION("none")
    {
        string view(&LibAllocatorV, "it's uv");
        string ret = view.replace_n("{}", "abc", 3);
        REQUIRE(ret == "it's uv");
    }
    SECTION("empty")
    {
        string view(&LibAllocatorV, "freelibcxx freelibcxx freelibcxx");
        string ret = view.replace("freelibcxx", "");
        REQUIRE(ret == "  ");
    }
}

TEST_CASE("string keeps its terminator", "string")
{
    string s(&LibAllocatorV, "hello");
    s.clear();
    REQUIRE(s.size() == 0);
    REQUIRE(s.cdata()[0] == '\0');

    s.resize(5);
    REQUIRE(s.size() == 5);
    REQUIRE(s.cdata()[5] == '\0');

    s.resize(10);
    REQUIRE(s.size() == 10);
    REQUIRE(s.cdata()[10] == '\0');

    s.resize(2);
    REQUIRE(s.size() == 2);
    REQUIRE(s.cdata()[2] == '\0');
}

TEST_CASE("string constructor from a view keeps its length", "string")
{
    const_string_view full("abcdef");
    const_string_view part = full.substr(2, 3);
    string s(part);
    REQUIRE(s.size() == part.size());
    REQUIRE(s == const_string_view("cde", 3));
    REQUIRE(s.const_view() == const_string_view("cde", 3));
}

TEST_CASE("string trim", "string")
{
    const_string_view padded("  hi  ");
    REQUIRE(padded.trim() == "hi");
    REQUIRE(padded.trim_begin() == "hi  ");
    REQUIRE(padded.trim_end() == "  hi");
}

TEST_CASE("string remove_n validates the range", "string")
{
    string s(&LibAllocatorV, "hello");
    REQUIRE_THROWS_AS(s.remove_n(4, 2), std::runtime_error);
    REQUIRE(s.size() == 5);
    REQUIRE(s == "hello");
}

TEST_CASE("string copy after shrinking does not over-report capacity", "string")
{
    char big[201];
    for (int i = 0; i < 200; i++)
        big[i] = static_cast<char>('a' + i % 26);
    big[200] = 0;

    string source(&LibAllocatorV, big, 200);
    source.remove_n(50, 150);
    REQUIRE(source.size() == 50);

    string copy = source;
    char more[71];
    for (int i = 0; i < 70; i++)
        more[i] = static_cast<char>('A' + i % 26);
    more[70] = 0;
    copy.append_buffer(more, 70);
    REQUIRE(copy.size() == 120);
    REQUIRE(const_string_view(copy.cdata(), 50) == const_string_view(big, 50));
    REQUIRE(const_string_view(copy.cdata() + 50, 70) == const_string_view(more, 70));
}

TEST_CASE("string append to itself", "string")
{
    string s(&LibAllocatorV);
    char original[41];
    for (int i = 0; i < 40; i++)
    {
        s.push_back(static_cast<char>('a' + i % 26));
    }
    memcpy(original, s.cdata(), 40);
    original[40] = 0;

    s.append(s);
    REQUIRE(s.size() == 80);
    REQUIRE(const_string_view(s.cdata(), 40) == const_string_view(original, 40));
    REQUIRE(const_string_view(s.cdata() + 40, 40) == const_string_view(original, 40));

    string small(&LibAllocatorV, "abc");
    small.append(small);
    REQUIRE(small == "abcabc");
}

TEST_CASE("string find at the end of the view", "string")
{
    const_string_view v("abcdefghij");
    REQUIRE(v.find_substr("fghij") == v.begin() + 5);
    REQUIRE(v.find_substr("fghzz") == v.end());
    REQUIRE(v.find_substr("abcdefghij") == v.begin());
    REQUIRE(v.find_substr("efghij") == v.begin() + 4); // m > 5 hash path

    REQUIRE(v.rfind_substr("ij") == v.begin() + 8);
    REQUIRE(v.rfind_substr("fghij") == v.begin() + 5);
    REQUIRE(v.rfind_substr("efghij") == v.begin() + 4);
    REQUIRE(v.rfind_substr("zzzzz") == v.end());

    const_string_view repeated("aaaaa");
    REQUIRE(repeated.find_substr("aa") == repeated.begin());
    REQUIRE(repeated.rfind_substr("aa") == repeated.begin() + 3);
}

TEST_CASE("string find matches std::string", "string")
{
    std::mt19937 rng(static_cast<uint32_t>(Catch::rngSeed()));
    for (int iteration = 0; iteration < 300; iteration++)
    {
        std::string haystack;
        const int n = static_cast<int>(rng() % 48);
        for (int i = 0; i < n; i++)
            haystack.push_back(static_cast<char>('a' + rng() % 3));

        std::string needle;
        const int m = 1 + static_cast<int>(rng() % 10);
        for (int i = 0; i < m; i++)
            needle.push_back(static_cast<char>('a' + rng() % 3));

        const_string_view hay(haystack.data(), haystack.size());
        const_string_view nee(needle.data(), needle.size());

        const size_t expected_find = haystack.find(needle);
        auto found = hay.find_substr(nee);
        if (expected_find == std::string::npos)
            REQUIRE(found == hay.end());
        else
            REQUIRE(found == hay.begin() + static_cast<ptrdiff_t>(expected_find));

        const size_t expected_rfind = haystack.rfind(needle);
        auto rfound = hay.rfind_substr(nee);
        if (expected_rfind == std::string::npos)
            REQUIRE(rfound == hay.end());
        else
            REQUIRE(rfound == hay.begin() + static_cast<ptrdiff_t>(expected_rfind));
    }
}

TEST_CASE("string replace with an empty pattern is a no-op", "string")
{
    string s(&LibAllocatorV, "abc");
    auto r = s.replace("", "x");
    REQUIRE(r == "abc");
    REQUIRE(r.size() == 3);
}

TEST_CASE("string view hashing uses the view length", "string")
{
    char storage[] = "abcdef";
    string_view view(storage, 3); // "abc"
    hasher<string_view> h;
    REQUIRE(h(view) == detail::murmur_hash2_64("abc", 3, 0));

    const_string_view cview(storage, 3);
    hasher<const_string_view> ch;
    REQUIRE(ch(cview) == detail::murmur_hash2_64("abc", 3, 0));
}

TEST_CASE("view lookup in a string keyed map", "string")
{
    hash_map<string, int> map(&LibAllocatorV);
    map.insert(string(&LibAllocatorV, "abc"), 7);
    const_string_view full("abcdef");
    auto found = map.get(full.substr(0, 3));
    REQUIRE(found.has_value());
    REQUIRE(found.value() == 7);
    REQUIRE(!map.get(full.substr(1, 3)).has_value());
}

TEST_CASE("shared literal string can be inspected", "string")
{
    string s = string::from_cstr("lit");
    REQUIRE(s.is_shared());
    REQUIRE(s.const_view() == const_string_view("lit", 3));
    REQUIRE(s == const_string_view("lit"));
    REQUIRE(s == "lit");
    string copy = s;
    REQUIRE(copy.is_shared());
    REQUIRE(copy == s);
}

TEST_CASE("shared string rejects mutation", "string")
{
    string s = string::from_cstr("lit");
    REQUIRE_THROWS_AS(s.append_buffer("x", 1), std::runtime_error);
    REQUIRE_THROWS_AS(s.push_back('x'), std::runtime_error);
    REQUIRE_THROWS_AS(s.resize(10), std::runtime_error);
    REQUIRE_THROWS_AS(s.remove_n(0, 1), std::runtime_error);
    REQUIRE(s == "lit");
    REQUIRE(s.size() == 3);
}

TEST_CASE("moved from string is reusable", "string")
{
    string source(&LibAllocatorV, "hello world");
    string target = std::move(source);
    REQUIRE(target == "hello world");
    REQUIRE(source.size() == 0);

    source.clear();
    REQUIRE(source.size() == 0);
    source.resize(3);
    REQUIRE(source.size() == 3);
    REQUIRE(source.cdata()[3] == '\0');
    source.append_buffer("abc", 3);
    REQUIRE(source.size() == 6);
}
