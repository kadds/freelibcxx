#include "freelibcxx/time.hpp"
#include "common.hpp"
#include "freelibcxx/string.hpp"
#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace freelibcxx;

std::vector<std::pair<uint64_t, const char *>> map{
    {1659334516UL, "2022-08-01 06:15:16"}, {1640995200UL, "2022-01-01 00:00:00"}, {1640930400UL, "2021-12-31 06:00:00"},
    {1640930400UL, "2021-12-31 06:00:00"}, {0UL, "1970-01-01 00:00:00"},          {86400UL, "1970-01-02 00:00:00"},
    {63072000UL, "1972-01-01 00:00:00"},   {63071999UL, "1971-12-31 23:59:59"},   {1582934400UL, "2020-02-29 00:00:00"},

};

TEST_CASE("format timestamp", "time")
{
    string ss(&LibAllocatorV);
    ss.resize(20);

    for (const auto [ts, str] : map)
    {
        tm_t t = tm_t::from_posix_seconds(ts).value();
        auto span = t.format(ss.span());
        REQUIRE(const_string_view(span) == str);
    }
}

TEST_CASE("from format time", "time")
{
    for (const auto [ts, str] : map)
    {
        const_string_view view(str);
        tm_t t = tm_t::from(view.span()).value_or(tm_t());
        REQUIRE(t.to_posix_seconds() == ts);
    }
}

TEST_CASE("negative posix timestamps", "time")
{
    auto before_epoch = tm_t::from_posix_seconds(-1);
    REQUIRE(before_epoch.has_value());
    REQUIRE(before_epoch->year == 1969);
    REQUIRE(before_epoch->month == 11);
    REQUIRE(before_epoch->mday == 31);
    REQUIRE(before_epoch->hours == 23);
    REQUIRE(before_epoch->minutes == 59);
    REQUIRE(before_epoch->seconds == 59);

    char buffer[32]{};
    auto rendered = before_epoch->format(span<char>(buffer, sizeof(buffer)));
    REQUIRE(const_string_view(rendered) == "1969-12-31 23:59:59");
    REQUIRE(before_epoch->to_posix_seconds() == -1);

    auto day_before = tm_t::from_posix_seconds(-86400);
    REQUIRE(day_before.has_value());
    REQUIRE(day_before->year == 1969);
    REQUIRE(day_before->month == 11);
    REQUIRE(day_before->mday == 31);
    REQUIRE(day_before->hours == 0);
    REQUIRE(day_before->minutes == 0);
    REQUIRE(day_before->seconds == 0);
    REQUIRE(day_before->to_posix_seconds() == -86400);
}

TEST_CASE("year day is zero based and consistent", "time")
{
    auto first = tm_t::from(const_string_view("2022-01-01 00:00:00").span());
    REQUIRE(first.has_value());
    REQUIRE(first->yday == 0);

    auto posix = tm_t::from_posix_seconds(1640995200); // 2022-01-01
    REQUIRE(posix.has_value());
    REQUIRE(posix->yday == first->yday);

    auto last = tm_t::from(const_string_view("2022-12-31 00:00:00").span());
    REQUIRE(last.has_value());
    REQUIRE(last->yday == 364);

    auto leap_last = tm_t::from(const_string_view("2020-12-31 00:00:00").span());
    REQUIRE(leap_last.has_value());
    REQUIRE(leap_last->yday == 365);

    auto leap_day = tm_t::from(const_string_view("2020-02-29 00:00:00").span());
    REQUIRE(leap_day.has_value());
    REQUIRE(leap_day->yday == 59);
}

TEST_CASE("time format reports the written length", "time")
{
    auto value = tm_t::from_posix_seconds(1640995200);
    REQUIRE(value.has_value());
    char buffer[2] = {'x', 'y'};
    auto rendered = value->format(span<char>(buffer, sizeof(buffer)));
    REQUIRE(rendered.size() == 0);
    REQUIRE(buffer[0] == 'x');
    REQUIRE(buffer[1] == 'y');
}
