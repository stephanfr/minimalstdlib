// Copyright 2024 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <CppUTest/TestHarness.h>

#include <chrono>

#include <stdint.h>

namespace
{

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
    TEST_GROUP (ChronoTests)
    {
    };
#pragma GCC diagnostic pop

    using namespace minstd::literals::chrono_literals;
    using namespace minstd::chrono;

    //  Everything a duration or a time point does can be done at compile time, as in C++20.

    struct test_clock
    {
        using duration = milliseconds;
        using rep = duration::rep;
        using period = duration::period;
        using time_point = minstd::chrono::time_point<test_clock>;
    };

    using test_time = test_clock::time_point;

    constexpr milliseconds Changed(milliseconds value)
    {
        value += 6ms;
        value -= 1ms;
        value *= 4;
        value /= 2;
        value %= 7;
        value %= 5ms;
        ++value;
        value++;
        --value;
        value--;

        return value;
    }

    constexpr test_time Moved(test_time when)
    {
        when += 10ms;
        when -= 3ms;

        return when;
    }

    static_assert(milliseconds{}.count() == 0);
    static_assert(Changed(5ms) == 1ms);
    static_assert((milliseconds::max().count() == INT64_MAX) && (milliseconds::min().count() == INT64_MIN));
    static_assert((duration_values<int64_t>::max() == INT64_MAX) && (duration_values<int64_t>::min() == INT64_MIN));

    static_assert(test_time().time_since_epoch() == 0ms);
    static_assert(test_time(5ms).time_since_epoch() == 5ms);
    static_assert(Moved(test_time(5ms)) == test_time(12ms));
    static_assert((test_time(5ms) + 10ms == test_time(15ms)) && (10ms + test_time(5ms) == test_time(15ms)));
    static_assert((test_time(5ms) - 2ms == test_time(3ms)) && (test_time(15ms) - test_time(5ms) == 10ms));
    static_assert((test_time(1ms) < test_time(2ms)) && (test_time(2ms) > test_time(1ms)) && (test_time(1ms) <= test_time(1ms)));
    static_assert((test_time(1ms) >= test_time(1ms)) && (test_time(1ms) != test_time(2ms)));
    static_assert(test_time::max().time_since_epoch() == milliseconds::max());
    static_assert(test_time::min().time_since_epoch() == milliseconds::min());
    static_assert(time_point_cast<seconds>(test_time(2500ms)).time_since_epoch() == 2s);
    static_assert(test_time(time_point<test_clock, seconds>(3s)) == test_time(3000ms));

    TEST(ChronoTests, DurationTests)
    {
        duration five_milliseconds = 5ms;
        duration ten_milliseconds = 10ms;
        duration twelve_milliseconds = 12ms;
        microseconds five_thousand_microseconds( five_milliseconds );

        CHECK_EQUAL(5, five_milliseconds.count());
        CHECK_EQUAL(10, ten_milliseconds.count());
        CHECK_EQUAL(12, twelve_milliseconds.count());
        CHECK_EQUAL(5000, five_thousand_microseconds.count());

        CHECK_EQUAL(15, (five_milliseconds + ten_milliseconds).count());
        CHECK_EQUAL(7, (twelve_milliseconds - five_milliseconds).count());
        CHECK_EQUAL(50, (five_milliseconds * 10).count());
        CHECK_EQUAL(2, (twelve_milliseconds / 6).count());

        CHECK_EQUAL(12, (twelve_milliseconds++).count());
        CHECK_EQUAL(13, twelve_milliseconds.count());
        CHECK_EQUAL(13, (twelve_milliseconds--).count());
        CHECK_EQUAL(12, twelve_milliseconds.count());

        CHECK_EQUAL(13, (++twelve_milliseconds).count());
        CHECK_EQUAL(12, (--twelve_milliseconds).count());

        CHECK_EQUAL(22, (twelve_milliseconds += ten_milliseconds).count());
        CHECK_EQUAL(12, (twelve_milliseconds -= ten_milliseconds).count());
        CHECK_EQUAL(120, (twelve_milliseconds *= 10).count());
        CHECK_EQUAL(12, (twelve_milliseconds /= 10).count());

        CHECK_EQUAL(20, (4 * five_milliseconds).count());
        CHECK_EQUAL(3, (twelve_milliseconds / 4).count());
        CHECK_EQUAL(3, (twelve_milliseconds / 4ms));
        CHECK_EQUAL(2, (twelve_milliseconds % 5).count());
        CHECK_EQUAL(2000, (twelve_milliseconds % 5000us).count());

        CHECK_EQUAL(2, (twelve_milliseconds %= 10).count());
        CHECK_EQUAL(2, twelve_milliseconds.count());
        CHECK_EQUAL(2, (twelve_milliseconds %= ten_milliseconds).count());
        CHECK_EQUAL(2, twelve_milliseconds.count());

        twelve_milliseconds = 12ms;

        CHECK_TRUE( five_milliseconds == 5ms );
        CHECK_TRUE( five_milliseconds == 5000us );
        CHECK_TRUE( five_milliseconds != ten_milliseconds );
        CHECK_TRUE( five_milliseconds < ten_milliseconds );
        CHECK_TRUE( 4000us < five_milliseconds );
        CHECK_TRUE( ten_milliseconds > five_milliseconds );
        CHECK_TRUE( ten_milliseconds > 4000us );
        CHECK_TRUE( ten_milliseconds >= five_milliseconds );
        CHECK_TRUE( five_milliseconds <= ten_milliseconds );
    }

    TEST(ChronoTests, CastTests)
    {
        //  Check casts to/from seconds.  This should exercise all the code paths in the duration_cast functions.

        CHECK_EQUAL(4, duration_cast<seconds>(4000000000ns).count());
        CHECK_EQUAL(4000000000, duration_cast<nanoseconds>(4s).count());
        CHECK_EQUAL(4, duration_cast<seconds>(4000000000.0ns).count());
        CHECK_EQUAL(4000000000, duration_cast<nanoseconds>(4.0s).count());

        CHECK_EQUAL(3, duration_cast<seconds>(3000000us).count());
        CHECK_EQUAL(3000000, duration_cast<microseconds>(3s).count());
        CHECK_EQUAL(3, duration_cast<seconds>(3000000.0us).count());
        CHECK_EQUAL(3000000, duration_cast<microseconds>(3.0s).count());

        CHECK_EQUAL(5000, duration_cast<milliseconds>(5s).count());
        CHECK_EQUAL(5, duration_cast<seconds>(5000ms).count());
        CHECK_EQUAL(5000, duration_cast<milliseconds>(5.0s).count());
        CHECK_EQUAL(5, duration_cast<seconds>(5000.0ms).count());

        CHECK_EQUAL(2, duration_cast<seconds>(2s).count());
        CHECK_EQUAL(2, duration_cast<seconds>(2.0s).count());

        CHECK_EQUAL(6, duration_cast<minutes>(360s).count());
        CHECK_EQUAL(360, duration_cast<seconds>(6min).count());
        CHECK_EQUAL(6, duration_cast<minutes>(360.0s).count());
        CHECK_EQUAL(360, duration_cast<seconds>(6.0min).count());

        CHECK_EQUAL(2, duration_cast<hours>(7200s).count());
        CHECK_EQUAL(7200, duration_cast<seconds>(2h).count());
        CHECK_EQUAL(2, duration_cast<hours>(7200.0s).count());
        CHECK_EQUAL(7200, duration_cast<seconds>(2.0h).count());
    }

    TEST(ChronoTests, TimePointTests)
    {
        time_point<milliseconds> now(5ms);
        time_point then = now + 5ms;

        CHECK_TRUE( now < then );
        CHECK_TRUE( then > now );
        CHECK_TRUE( now <= then );
        CHECK_TRUE( then >= now );
        CHECK_TRUE( now != then );
        CHECK_TRUE( now == now );

        CHECK_EQUAL(5, (then - now).count());
        CHECK_EQUAL(5, duration_cast<milliseconds>(then - now).count());
        CHECK_EQUAL(5, duration_cast<milliseconds>(5ms).count());

        time_point<milliseconds> now2 = time_point_cast<milliseconds>(now);
        CHECK_EQUAL(5, now2.time_since_epoch().count());

        now2 += 1s;
        CHECK_EQUAL(1005, now2.time_since_epoch().count());
        now2 -= 2s;
        CHECK_EQUAL(-995, now2.time_since_epoch().count());

        CHECK_EQUAL(1000, (now + 995ms).time_since_epoch().count());
        CHECK_EQUAL(500, (495ms + now).time_since_epoch().count());
        CHECK_EQUAL(3, (now - 2ms).time_since_epoch().count());

        time_point<seconds> now3(7s);
        time_point<seconds> now4(now3);
        CHECK_EQUAL(7, now4.time_since_epoch().count());
    }

    TEST(ChronoTests, DurationArithmeticWithUnrelatedPeriods)
    {
        //  There was no common_type specialization for duration, so durations whose periods are not multiples of
        //      each other could not be added, subtracted or compared.
        using thirds = minstd::chrono::duration<int64_t, minstd::ratio<1, 3>>;
        using halves = minstd::chrono::duration<int64_t, minstd::ratio<1, 2>>;

        auto sum = thirds(1) + halves(1); //  common period is 1/6

        CHECK_EQUAL(5, sum.count());
        CHECK_EQUAL(1, (decltype(sum)::period::num));
        CHECK_EQUAL(6, (decltype(sum)::period::den));
        CHECK_EQUAL(-1, (thirds(1) - halves(1)).count());
        CHECK(thirds(3) == halves(2));
        CHECK(thirds(1) < halves(1));

        using millis = minstd::chrono::duration<int64_t, minstd::milli>;
        using seconds = minstd::chrono::duration<int64_t>;

        CHECK((minstd::is_same<minstd::common_type<millis, seconds>::type, millis>::value)); //  related periods unchanged
    }
} // namespace
