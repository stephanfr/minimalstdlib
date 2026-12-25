// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <CppUTest/TestHarness.h>

#include <bytes>

#include <stdint.h>

namespace
{
    using minstd::byte_buffer;
    using minstd::byte_region;
    using minstd::byte_view;
    using minstd::equal_bytes;

    constexpr uint8_t COUNTING[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};

    //  Another library's type that holds bytes.

    struct foreign_bytes
    {
        const uint8_t *data() const
        {
            return COUNTING;
        }

        size_t length() const
        {
            return sizeof(COUNTING);
        }
    };

    template <typename T>
    concept viewable = requires(T &&owner) { static_cast<T &&>(owner).view(); };

    template <typename T>
    concept comparable = requires(const T &a, const T &b) { a == b; };

    //  A view of a temporary's bytes would dangle once the statement ends.

    static_assert(viewable<const byte_buffer<4> &> && !viewable<byte_buffer<4>>);
    static_assert(!comparable<byte_view>);

    constexpr minstd::array<uint8_t, 4> built_at_compile_time() noexcept
    {
        minstd::array<uint8_t, 4> bytes{};

        byte_region(bytes).subregion(1).put(byte_view(COUNTING));

        return bytes;
    }

    constexpr minstd::array<uint8_t, 4> BUILT = built_at_compile_time();

    static_assert(byte_view(BUILT).be32(0) == 0x00010203);
    static_assert(equal_bytes(byte_view(COUNTING).first(3), byte_view(BUILT).subview(1)));

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
    TEST_GROUP(ByteViewTests)
    {
    };

    TEST_GROUP(ByteRegionTests)
    {
    };

    TEST_GROUP(ByteBufferTests)
    {
    };
#pragma GCC diagnostic pop

    TEST(ByteViewTests, WordsAreReadInEitherOrderAtAnyAlignment)
    {
        const byte_view view(COUNTING);

        CHECK_EQUAL(0x0203, view.be16(1));
        CHECK_EQUAL(0x0302, view.le16(1));
        CHECK_EQUAL(0x02030405U, view.be32(1));
        CHECK_EQUAL(0x05040302U, view.le32(1));
        CHECK_TRUE(view.be64(1) == 0x0203040506070809ULL);
        CHECK_TRUE(view.le64(1) == 0x0908070605040302ULL);
    }

    TEST(ByteViewTests, BytesPastTheEndAreZeros)
    {
        const byte_view view(COUNTING);

        CHECK_EQUAL(9, view[8]);
        CHECK_EQUAL(0, view[9]);
        CHECK_EQUAL(0, view[SIZE_MAX]);

        CHECK_EQUAL(0x0900, view.be16(8));
        CHECK_EQUAL(0x0009, view.le16(8));

        //  At every offset, a word is the bytes that are there and zeros.

        for (size_t offset = 0; offset < 12; offset++)
        {
            uint64_t big = 0;
            uint64_t little = 0;

            for (size_t i = 0; i < 8; i++)
            {
                big = (big << 8) | view[offset + i];
                little |= static_cast<uint64_t>(view[offset + i]) << (8 * i);
            }

            CHECK_TRUE(view.be64(offset) == big);
            CHECK_TRUE(view.le64(offset) == little);
            CHECK_EQUAL(static_cast<uint32_t>(big >> 32), view.be32(offset));
            CHECK_EQUAL(static_cast<uint32_t>(little), view.le32(offset));
        }

        CHECK_TRUE(byte_view().be64(0) == 0);
    }

    TEST(ByteViewTests, AnOffsetThatWouldWrapRoundReadsZeros)
    {
        const byte_view view(COUNTING);

        for (size_t back = 0; back < 8; back++)
        {
            CHECK_EQUAL(0, view.be16(SIZE_MAX - back));
            CHECK_EQUAL(0, view.le16(SIZE_MAX - back));
            CHECK_EQUAL(0U, view.be32(SIZE_MAX - back));
            CHECK_EQUAL(0U, view.le32(SIZE_MAX - back));
            CHECK_TRUE(view.be64(SIZE_MAX - back) == 0);
            CHECK_TRUE(view.le64(SIZE_MAX - back) == 0);
        }
    }

    TEST(ByteViewTests, SubviewsAreCutToTheView)
    {
        const byte_view view(COUNTING);

        POINTERS_EQUAL(COUNTING, view.first(2).data());
        CHECK_EQUAL(2U, view.first(2).length());
        CHECK_EQUAL(9U, view.first(100).length());
        CHECK_EQUAL(8, view.subview(7)[0]);
        CHECK_EQUAL(2U, view.subview(7).length());
        CHECK_EQUAL(1U, view.subview(1, 1).length());
        CHECK_EQUAL(2U, view.subview(7, 100).length());
        CHECK_TRUE(view.subview(9).empty());
        CHECK_TRUE(view.subview(SIZE_MAX, SIZE_MAX).empty());
        CHECK_TRUE(byte_view().first(3).empty());
    }

    TEST(ByteViewTests, NoBytesOrANullPointerIsEmpty)
    {
        const uint8_t *nothing = nullptr;

        CHECK_TRUE(byte_view(nothing, 100).empty());
        CHECK_EQUAL(0, byte_view(nothing, 100)[0]);
        CHECK_TRUE(byte_view(COUNTING, 0).data() == nullptr);
    }

    TEST(ByteViewTests, OtherHoldersOfBytesConvert)
    {
        const minstd::array<uint8_t, 4> bytes = {1, 2, 3, 4};
        const byte_view foreign = foreign_bytes();

        POINTERS_EQUAL(COUNTING, foreign.data());
        CHECK_EQUAL(sizeof(COUNTING), foreign.length());

        POINTERS_EQUAL(bytes.data(), byte_view(bytes).data());
        CHECK_EQUAL(4U, byte_view(bytes).length());
        CHECK_EQUAL(3U, byte_view(bytes, 3).length());
        CHECK_EQUAL(4U, byte_view(bytes, 5).length());
        CHECK_TRUE(byte_view(bytes, 0).empty());
    }

    TEST(ByteViewTests, EqualBytesComparesLengthAndEveryByte)
    {
        const byte_view view(COUNTING);

        CHECK_TRUE(equal_bytes(view, view));
        CHECK_TRUE(equal_bytes(byte_view(), view.first(0)));
        CHECK_FALSE(equal_bytes(view, view.first(8)));

        for (size_t i = 0; i < sizeof(COUNTING); i++)
        {
            uint8_t changed[sizeof(COUNTING)];

            byte_region(changed).put(view);
            changed[i] ^= 0x80;

            CHECK_FALSE(equal_bytes(view, changed));
        }
    }

    TEST(ByteRegionTests, WritesAreCutToTheRegionAndNothingOutsideItChanges)
    {
        uint8_t bytes[6] = {};
        const byte_region middle = byte_region(bytes).subregion(1, 4);

        middle.put(COUNTING);
        CHECK_TRUE(equal_bytes(byte_view({0, 1, 2, 3, 4, 0}), bytes));

        middle.exclusive_or(byte_view(COUNTING).first(3));
        CHECK_TRUE(equal_bytes(byte_view({0, 0, 0, 0, 4, 0}), bytes));

        CHECK_EQUAL(3U, middle.copy_in(1, COUNTING));
        CHECK_EQUAL(1U, middle.copy_in(0, byte_view(COUNTING).subview(8)));
        CHECK_EQUAL(0U, middle.copy_in(4, COUNTING));
        CHECK_TRUE(equal_bytes(byte_view({0, 9, 1, 2, 3, 0}), bytes));

        bytes[0] = 0xFF;
        bytes[5] = 0xFF;
        middle.clear();
        CHECK_TRUE(equal_bytes(byte_view({0xFF, 0, 0, 0, 0, 0xFF}), bytes));
    }

    TEST(ByteRegionTests, ASubregionIsCutToTheRegionAndEmptyPastIt)
    {
        minstd::array<uint8_t, 8> bytes{};
        const byte_region whole(bytes);

        CHECK_EQUAL(3U, whole.subregion(5).length());
        CHECK_EQUAL(3U, whole.subregion(5, 100).length());
        CHECK_EQUAL(0U, whole.subregion(8).length());
        CHECK_EQUAL(0U, whole.subregion(SIZE_MAX, 1).length());
        CHECK_EQUAL(0U, byte_region().length());
        CHECK_EQUAL(0U, byte_region(nullptr, 5).length());
        CHECK_EQUAL(0U, byte_region(bytes.data(), 0).copy_in(0, whole.view()));
    }

    TEST(ByteBufferTests, AppendsInOrderAndCutsOffWhatDoesNotFit)
    {
        const minstd::array<uint8_t, 4> tail = {0xC1, 0xC2, 0xC3, 0xC4};
        byte_buffer<8> buffer;

        CHECK_EQUAL(0U, buffer.length());
        CHECK_EQUAL(8U, buffer.remaining());

        buffer.append(0x01);
        buffer.append_be16(0x0203);
        buffer.append_be32(0x04050607);
        buffer.append(byte_view(tail));
        buffer.append_be32(0xFFFFFFFF);
        buffer.append_zeros(100);

        CHECK_EQUAL(8U, buffer.length());
        CHECK_EQUAL(0U, buffer.remaining());
        CHECK_TRUE(equal_bytes(byte_view({0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0xC1}), buffer.view()));
    }

    TEST(ByteBufferTests, PutRewritesOnlyWhatWasWritten)
    {
        byte_buffer<8> buffer;

        buffer.append_zeros(4);
        buffer.put_be16(2, 0xABCD);
        buffer.put_be16(3, 0x1111); //  would run past length()
        buffer.put_be16(100, 0x1111);

        CHECK_EQUAL(4U, buffer.length());
        CHECK_TRUE(equal_bytes(byte_view({0, 0, 0xAB, 0xCD}), buffer.view()));
    }

    TEST(ByteBufferTests, PutCanMoveABuffersOwnBytes)
    {
        byte_buffer<32> buffer;

        for (uint8_t i = 0; i < 32; i++)
        {
            buffer.append(i);
        }

        buffer.put(1, buffer.view());

        CHECK_EQUAL(0, buffer.view()[0]);

        for (uint8_t i = 1; i < 32; i++)
        {
            CHECK_EQUAL(i - 1, buffer.view()[i]);
        }
    }

    TEST(ByteBufferTests, CopiesCarryTheBytesInUse)
    {
        const minstd::array<uint8_t, 3> bytes = {7, 8, 9};
        byte_buffer<16> original(bytes);
        byte_buffer<16> copy(original);
        byte_buffer<16> assigned;

        assigned.append(0xEE);
        assigned = original;
        original.clear();

        CHECK_TRUE(equal_bytes(bytes, copy.view()));
        CHECK_TRUE(equal_bytes(bytes, assigned.view()));
        CHECK_EQUAL(0U, original.length());
    }
}
