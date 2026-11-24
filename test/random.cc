#include "freelibcxx/random.hpp"
#include "catch2/internal/catch_run_context.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
using namespace freelibcxx;

template <typename E> void testing()
{
    E engine(Catch::rngSeed());

    random_generator rng(engine);
    rng();

    SECTION("range int")
    {
        auto val = rng.gen_range(-1, 10);
        REQUIRE(val >= -1);
        REQUIRE(val < 10);
    }
    SECTION("range uint")
    {
        auto val = rng.gen_range(1UL, 10000UL);
        REQUIRE(val >= 1UL);
        REQUIRE(val < 10000UL);
    }
    SECTION("range single") { REQUIRE(rng.gen_range(1UL, 2UL) == 1UL); }

    uint64_t x = 0;
    for (int i = 0; i < 1000'0000; i++)
    {
        x += rng.gen_range(1UL, 3UL);
    }
    REQUIRE(x >= 10);
}

TEST_CASE("mt19937 rng", "random") { testing<mt19937_random_engine>(); }
TEST_CASE("linear rng", "random") { testing<linear_random_engine>(); }

TEST_CASE("mt19937 pick after a full state block", "random")
{
    mt19937_random_engine engine(1);
    for (int i = 0; i < 624; i++)
    {
        (void)engine();
    }
    (void)engine.pick(); // index_ == N must not read past state_
    for (int i = 0; i < 1000; i++)
    {
        REQUIRE(engine() <= 0xFFFFFFFFULL);
    }
}

TEST_CASE("random range rejects an empty range", "random")
{
    mt19937_random_engine engine(1);
    random_generator<mt19937_random_engine> rng(engine);
    REQUIRE_THROWS_AS(rng.gen_range(1, 1), std::runtime_error);
}
