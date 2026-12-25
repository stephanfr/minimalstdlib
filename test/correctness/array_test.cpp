// Copyright 2023 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <CppUTest/TestHarness.h>

#include <stdint.h>

#include <minstdconfig.h>

#include <array>

namespace
{

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
    TEST_GROUP (ArrayTests)
    {
    };
#pragma GCC diagnostic pop

    class test_element
    {
    public:
        test_element()
            : value_(0)
        {
        }

        explicit test_element(uint32_t value)
            : value_(value)
        {
        }

        test_element(const test_element &) = default;

        uint32_t value() const
        {
            return value_;
        }

        uint32_t &value()
        {
            return value_;
        }

    private:
        uint32_t value_;
    };

    TEST(ArrayTests, ZeroLengthArray)
    {
        minstd::array<uint32_t, 0> test_array;

        CHECK_EQUAL(test_array.size(), 0);
        CHECK_EQUAL(test_array.max_size(), 0);
        CHECK_EQUAL(test_array.begin(), test_array.end());
        CHECK(test_array.empty());
    }

    TEST(ArrayTests, TestArrayWithIntrinsic)
    {
        minstd::array<uint32_t, 10> test_array;

        test_array[0] = 10;
        test_array[1] = 11;
        test_array[2] = 12;
        test_array[3] = 13;
        test_array[4] = 14;
        test_array[5] = 15;
        test_array[6] = 16;
        test_array[7] = 17;
        test_array[8] = 18;
        test_array[9] = 19;

        CHECK_EQUAL(test_array.front(), 10);
        CHECK_EQUAL(test_array.back(), 19);
        CHECK_EQUAL(test_array.size(), 10);
        CHECK_EQUAL(test_array.max_size(), 10);
        CHECK(!test_array.empty());

        CHECK_EQUAL(test_array[0], 10);
        CHECK_EQUAL(test_array[1], 11);
        CHECK_EQUAL(test_array[2], 12);
        CHECK_EQUAL(test_array[3], 13);
        CHECK_EQUAL(test_array[4], 14);
        CHECK_EQUAL(test_array[5], 15);
        CHECK_EQUAL(test_array[6], 16);
        CHECK_EQUAL(test_array[7], 17);
        CHECK_EQUAL(test_array[8], 18);
        CHECK_EQUAL(test_array[9], 19);

        size_t value = 10;

        for (auto itr = test_array.begin(); itr != test_array.end(); itr++, value++)
        {
            CHECK_EQUAL(*itr, value);
        }
    }

    TEST(ArrayTests, TestArrayWithClass)
    {
        minstd::array<test_element, 5> test_array;

        test_array[0] = test_element(110);
        test_array[1] = test_element(111);
        test_array[2] = test_element(112);
        test_array[3] = test_element(113);
        test_array[4] = test_element(114);

        CHECK_EQUAL(test_array.front().value(), 110);
        CHECK_EQUAL(test_array.back().value(), 114);
        CHECK_EQUAL(test_array.size(), 5);
        CHECK_EQUAL(test_array.max_size(), 5);
        CHECK(!test_array.empty());

        CHECK_EQUAL(test_array[0].value(), 110);
        CHECK_EQUAL(test_array[1].value(), 111);
        CHECK_EQUAL(test_array[2].value(), 112);
        CHECK_EQUAL(test_array[3].value(), 113);
        CHECK_EQUAL(test_array[4].value(), 114);

        size_t value = 110;

        for (auto itr = test_array.begin(); itr != test_array.end(); itr++, value++)
        {
            CHECK_EQUAL(itr->value(), value);
        }
    }

    TEST(ArrayTests, TestArrayFillWithClass)
    {
        minstd::array<test_element, 5> test_array;

        test_array.fill(test_element(200));

        test_array[0].value() += 0;
        test_array[1].value() += 1;
        test_array[2].value() += 2;
        test_array.at(3).value() += 3;
        test_array.at(4).value() += 4;

        CHECK_EQUAL(test_array.front().value(), 200);
        CHECK_EQUAL(test_array.back().value(), 204);
        CHECK_EQUAL(test_array.size(), 5);
        CHECK_EQUAL(test_array.max_size(), 5);
        CHECK(!test_array.empty());

        CHECK_EQUAL(test_array.at(0).value(), 200);
        CHECK_EQUAL(test_array.at(1).value(), 201);
        CHECK_EQUAL(test_array.at(2).value(), 202);
        CHECK_EQUAL(test_array.at(3).value(), 203);
        CHECK_EQUAL(test_array.at(4).value(), 204);

        size_t value = 200;

        for (auto itr = test_array.begin(); itr != test_array.end(); itr++, value++)
        {
            CHECK_EQUAL(itr->value(), value);
        }
    }

    TEST(ArrayTests, Initialization)
    {
        minstd::array<int, 5> test_array = {1, 2, 3, 4, 5};

        CHECK_EQUAL(test_array[0], 1);
        CHECK_EQUAL(test_array[1], 2);
        CHECK_EQUAL(test_array[2], 3);
        CHECK_EQUAL(test_array[3], 4);
        CHECK_EQUAL(test_array[4], 5);
    }

    constexpr uint32_t sum_built_at_compile_time()
    {
        minstd::array<uint32_t, 4> values{};
        uint32_t sum = 0;

        values.fill(2);
        values.front() = 1;
        *(values.data() + 1) = 3;

        for (const uint32_t value : values)
        {
            sum += value;
        }

        return values.empty() ? 0 : sum;
    }

    static_assert(sum_built_at_compile_time() == 8);

    TEST(ArrayTests, MakeArray)
    {
        minstd::array<int, 5> test_array = minstd::make_array<int>(1, 2, 3, 4, 5);

        CHECK_EQUAL(test_array[0], 1);
        CHECK_EQUAL(test_array[1], 2);
        CHECK_EQUAL(test_array[2], 3);
        CHECK_EQUAL(test_array[3], 4);
        CHECK_EQUAL(test_array[4], 5);
    }

    struct move_tracked
    {
        int value = 0;
        bool moved_from = false;

        move_tracked(int v = 0) : value(v) {}
        move_tracked(const move_tracked &other) : value(other.value) {}
        move_tracked(move_tracked &&other) : value(other.value) { other.moved_from = true; }
        move_tracked &operator=(const move_tracked &other) = default;
    };

    TEST(ArrayTests, MakeArrayCopiesLvaluesAndMovesRvalues)
    {
        //  make_array forwarded every argument as T, i.e. cast lvalues to rvalues and moved from them.
        move_tracked a(1), b(2);

        auto values = minstd::make_array<move_tracked>(a, b);

        CHECK_FALSE(a.moved_from); //  before: true
        CHECK_FALSE(b.moved_from);
        CHECK_EQUAL(1, values[0].value);
        CHECK_EQUAL(2, values[1].value);

        move_tracked c(3);
        auto moved = minstd::make_array<move_tracked>(minstd::move(c), 4);

        CHECK_TRUE(c.moved_from);
        CHECK_EQUAL(3, moved[0].value);
        CHECK_EQUAL(4, moved[1].value);
    }
}
