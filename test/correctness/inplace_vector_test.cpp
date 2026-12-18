// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <CppUTest/TestHarness.h>

#include <stdint.h>

#include <inplace_vector>

namespace
{
    using vector_type = minstd::inplace_vector<uint32_t, 3>;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
    TEST_GROUP(InplaceVectorTests)
    {
        vector_type vector;

        //  The vector holds 0, 1, ... count - 1, seen the same way through every accessor.

        void CheckHolds(const vector_type &held, uint32_t count)
        {
            uint32_t next = 0;

            for (const uint32_t value : held)
            {
                CHECK_EQUAL(next, value);
                CHECK_EQUAL(next, held[next]);
                next++;
            }

            CHECK_EQUAL(count, next);
            CHECK_EQUAL(count, held.size());
            CHECK_EQUAL(count == 0, held.empty());

            if (count > 0)
            {
                CHECK_EQUAL(0u, held.front());
                CHECK_EQUAL(count - 1, held.back());
            }
        }
    };
#pragma GCC diagnostic pop

    TEST(InplaceVectorTests, CapacityIsFixedByTheType)
    {
        static_assert(vector_type::capacity() == 3);
        static_assert(vector_type::max_size() == 3);
        static_assert(sizeof(vector_type) <= (3 * sizeof(uint32_t)) + sizeof(size_t) + sizeof(size_t));

        CHECK_EQUAL(3u, vector.capacity());
        CheckHolds(vector, 0);
    }

    TEST(InplaceVectorTests, KeepsWhatIsAddedInOrder)
    {
        for (uint32_t i = 0; i < vector_type::capacity(); i++)
        {
            vector.push_back(i);
            CheckHolds(vector, i + 1);
        }
    }

    TEST(InplaceVectorTests, PopBackAndClearShortenIt)
    {
        vector.push_back(0);
        vector.push_back(1);
        vector.push_back(2);

        vector.pop_back();
        CheckHolds(vector, 2);

        vector.push_back(2);
        CheckHolds(vector, 3);

        vector.clear();
        CheckHolds(vector, 0);

        vector.push_back(0);
        CheckHolds(vector, 1);
    }

    TEST(InplaceVectorTests, ElementsChangeInPlace)
    {
        vector.push_back(7);
        vector.push_back(8);

        vector[0] = 0;
        vector.back() = 1;
        CheckHolds(vector, 2);

        vector.front() = 5;
        CHECK_EQUAL(5u, vector[0]);
    }

    TEST(InplaceVectorTests, ACopyIsIndependent)
    {
        vector.push_back(0);
        vector.push_back(1);

        vector_type copy = vector;
        vector_type assigned;

        assigned.push_back(9);
        assigned = vector;

        vector.clear();

        CheckHolds(copy, 2);
        CheckHolds(assigned, 2);
        CheckHolds(vector, 0);
    }

    TEST(InplaceVectorTests, AZeroCapacityVectorIsAlwaysEmpty)
    {
        const minstd::inplace_vector<uint32_t, 0> none;
        uint32_t visited = 0;

        for (const uint32_t value : none)
        {
            (void)value;
            visited++;
        }

        static_assert(minstd::inplace_vector<uint32_t, 0>::capacity() == 0);
        CHECK_EQUAL(0u, visited);
        CHECK_TRUE(none.empty());
        CHECK_TRUE(none.begin() == none.end());
    }
}
