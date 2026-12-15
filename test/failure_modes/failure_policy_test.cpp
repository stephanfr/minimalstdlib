// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <CppUTest/TestHarness.h>

#include <minstdconfig.h>

#include <avl_tree>
#include <expected>
#include <forward_list>
#include <inplace_vector>
#include <list>
#include <result>
#include <lockfree/spsc_queue>
#include <vector>

#include <stddef.h>
#include <stdint.h>

namespace
{
    struct failure_event_record
    {
        const char *reason = nullptr;
        const char *message = nullptr;
        const char *file = nullptr;
        int line = 0;
        int call_count = 0;
    };

    failure_event_record g_failure_event;

    void reset_failure_event()
    {
        g_failure_event.reason = nullptr;
        g_failure_event.message = nullptr;
        g_failure_event.file = nullptr;
        g_failure_event.line = 0;
        g_failure_event.call_count = 0;
    }

    void record_failure_event(const char *reason,
                              const char *message,
                              const char *file,
                              int line)
    {
        g_failure_event.reason = reason;
        g_failure_event.message = message;
        g_failure_event.file = file;
        g_failure_event.line = line;
        g_failure_event.call_count++;
    }

    bool contains_text(const char *text, const char *needle)
    {
        if (text == nullptr || needle == nullptr)
        {
            return false;
        }

        if (*needle == '\0')
        {
            return true;
        }

        for (const char *start = text; *start != '\0'; ++start)
        {
            const char *candidate = start;
            const char *pattern = needle;

            while (*candidate != '\0' && *pattern != '\0' && *candidate == *pattern)
            {
                ++candidate;
                ++pattern;
            }

            if (*pattern == '\0')
            {
                return true;
            }
        }

        return false;
    }

    template <typename T>
    class failing_allocator_type : public minstd::allocator<T>
    {
    public:
        size_t max_size() const noexcept override
        {
            return __SIZE_MAX__ / sizeof(T);
        }

        T *allocate(size_t num_elements) override
        {
            (void)num_elements;
            return nullptr;
        }

        void deallocate(T *ptr, size_t num_elements) override
        {
            (void)ptr;
            (void)num_elements;
        }
    };

    template <typename T>
    class guarded_allocator : public minstd::allocator<T>
    {
    public:
        static constexpr unsigned char GUARD = 0xA5;

        size_t max_size() const noexcept override { return 64; }

        T *allocate(size_t n) override
        {
            memset(storage_, GUARD, sizeof(storage_));
            return reinterpret_cast<T *>(storage_);
        }

        void deallocate(T *, size_t) override {}

        bool guard_intact(size_t n) const
        {
            for (size_t i = sizeof(T) * n; i < sizeof(storage_); i++)
            {
                if (storage_[i] != GUARD) { return false; }
            }
            return true;
        }

    private:
        alignas(T) unsigned char storage_[sizeof(T) * 8];
    };

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
    TEST_GROUP(FailurePolicyTests)
    {
        minstd::failure_hook_type previous_hook_ = nullptr;

        void setup() override
        {
            reset_failure_event();
            previous_hook_ = minstd::set_failure_hook(record_failure_event);
        }

        void teardown() override
        {
            minstd::set_failure_hook(previous_hook_);
        }
    };
#pragma GCC diagnostic pop

    TEST(FailurePolicyTests, ContractViolationLogsWithoutTrap)
    {
        MINIMAL_STD_ASSERT(false);

        CHECK_EQUAL(1, g_failure_event.call_count);
        CHECK(g_failure_event.reason != nullptr);
        CHECK(g_failure_event.message != nullptr);
        CHECK(g_failure_event.file != nullptr);
        CHECK(g_failure_event.line > 0);
        STRCMP_EQUAL("contract_violation", g_failure_event.reason);
        STRCMP_EQUAL("false", g_failure_event.message);
    }

    TEST(FailurePolicyTests, OutOfMemoryLogsWithoutTrap)
    {
        const int expected_line = __LINE__ + 1;
        MINIMAL_STD_OUT_OF_MEMORY(64u, alignof(uint32_t));

        CHECK_EQUAL(1, g_failure_event.call_count);
        CHECK(g_failure_event.reason != nullptr);
        CHECK(g_failure_event.message != nullptr);
        CHECK(g_failure_event.file != nullptr);
        CHECK(g_failure_event.line > 0);
        STRCMP_EQUAL("allocation_failure", g_failure_event.reason);
        STRCMP_EQUAL("MINIMAL_STD_OUT_OF_MEMORY", g_failure_event.message);
        STRCMP_EQUAL(__FILE__, g_failure_event.file);
        CHECK_EQUAL(expected_line, g_failure_event.line);
    }

    TEST(FailurePolicyTests, InvalidOptionalAccessLogsWithoutTrap)
    {
        const int expected_line = __LINE__ + 1;
        minstd::invalid_optional_access(__FILE__, __LINE__);

        CHECK_EQUAL(1, g_failure_event.call_count);
        CHECK(g_failure_event.reason != nullptr);
        CHECK(g_failure_event.message != nullptr);
        CHECK(g_failure_event.file != nullptr);
        CHECK(g_failure_event.line > 0);
        STRCMP_EQUAL("invalid_optional_access", g_failure_event.reason);
        STRCMP_EQUAL("invalid_optional_access", g_failure_event.message);
        STRCMP_EQUAL(__FILE__, g_failure_event.file);
        CHECK_EQUAL(expected_line, g_failure_event.line);
    }

    TEST(FailurePolicyTests, InvalidExpectedAccessLogsWithoutTrap)
    {
        const int expected_line = __LINE__ + 1;
        minstd::invalid_expected_access(__FILE__, __LINE__);

        CHECK_EQUAL(1, g_failure_event.call_count);
        STRCMP_EQUAL("invalid_expected_access", g_failure_event.reason);
        STRCMP_EQUAL("invalid_expected_access", g_failure_event.message);
        STRCMP_EQUAL(__FILE__, g_failure_event.file);
        CHECK_EQUAL(expected_line, g_failure_event.line);
    }

    TEST(FailurePolicyTests, ExpectedWrongSideAccessIsReported)
    {
        const minstd::expected<uint32_t, uint32_t> value(24U);
        const minstd::expected<uint32_t, uint32_t> error(minstd::unexpected(7U));
        const minstd::expected<void, uint32_t> success;

        (void)value.value();
        (void)error.error();
        CHECK_EQUAL(0, g_failure_event.call_count);

        (void)error.value();
        (void)value.error();
        (void)success.error();
        CHECK_EQUAL(3, g_failure_event.call_count);
        STRCMP_EQUAL("invalid_expected_access", g_failure_event.reason);
    }

    TEST(FailurePolicyTests, DereferencingAFailureIsReported)
    {
        struct pair_of_values
        {
            uint32_t first_;
            uint32_t second_;
        };

        enum class code : uint32_t
        {
            SUCCESS = 0,
            FAILED,
        };

        uint32_t referent = 5U;
        const minstd::expected<pair_of_values, uint32_t> value(pair_of_values{1U, 2U});
        const minstd::expected<pair_of_values, uint32_t> error(minstd::unexpected(7U));
        minstd::expected<pair_of_values, uint32_t> changeable_error(minstd::unexpected(7U));
        const minstd::expected<void, uint32_t> void_error(minstd::unexpected(7U));
        const minstd::value_result<code, uint32_t> value_result_error(minstd::unexpected(code::FAILED));
        const minstd::reference_result<code, uint32_t> reference(referent);
        const minstd::reference_result<code, uint32_t> reference_error(minstd::unexpected(code::FAILED));

        (void)*value;
        (void)value->first_;
        (void)*reference;
        (void)*reference.operator->();
        CHECK_EQUAL(0, g_failure_event.call_count);

        (void)*error;
        (void)error->first_;
        (void)*minstd::move(error);
        (void)*changeable_error;
        (void)changeable_error->first_;
        (void)*minstd::move(changeable_error);
        *void_error;
        (void)*value_result_error;
        (void)reference_error.operator*();
        (void)reference_error.operator->();
        CHECK_EQUAL(10, g_failure_event.call_count);
        STRCMP_EQUAL("invalid_expected_access", g_failure_event.reason);
    }

    TEST(FailurePolicyTests, SpscQueueConstructorOomLogsWithoutTrap)
    {
        static constexpr size_t QUEUE_CAPACITY = 8;

        failing_allocator_type<uint32_t> allocator;
        minstd::spsc_queue<uint32_t> queue(allocator, QUEUE_CAPACITY);

        CHECK(queue.empty());
        CHECK_EQUAL(QUEUE_CAPACITY - 1, queue.capacity());

        CHECK_EQUAL(1, g_failure_event.call_count);
        CHECK(g_failure_event.reason != nullptr);
        CHECK(g_failure_event.message != nullptr);
        CHECK(g_failure_event.file != nullptr);
        CHECK(g_failure_event.line > 0);
        STRCMP_EQUAL("allocation_failure", g_failure_event.reason);
        STRCMP_EQUAL("MINIMAL_STD_OUT_OF_MEMORY", g_failure_event.message);
        CHECK(contains_text(g_failure_event.file, "include/lockfree/spsc_queue"));
    }

    TEST(FailurePolicyTests, InplaceVectorIgnoresAddingWhenFullAndRemovingWhenEmpty)
    {
        minstd::inplace_vector<uint32_t, 2> v;

        v.push_back(1u);
        v.push_back(2u);
        v.push_back(3u);

        CHECK_EQUAL(1, g_failure_event.call_count);
        STRCMP_EQUAL("contract_violation", g_failure_event.reason);
        CHECK(contains_text(g_failure_event.file, "include/inplace_vector"));
        CHECK_EQUAL(2u, v.size());
        CHECK_EQUAL(2u, v.back());

        v.clear();
        v.pop_back();

        CHECK_EQUAL(2, g_failure_event.call_count);
        CHECK_TRUE(v.empty());
    }

    TEST(FailurePolicyTests, VectorEmplaceBackWhenFullDoesNotOverflow)
    {
        guarded_allocator<uint32_t> allocator;
        minstd::vector<uint32_t> v(allocator, 2);

        v.emplace_back(1u);
        v.emplace_back(2u);
        v.emplace_back(3u); //  contract violation is logged; must not write element [2]

        CHECK_EQUAL(1, g_failure_event.call_count);
        CHECK_EQUAL(2u, v.size());
        CHECK(allocator.guard_intact(2)); //  before: bytes 8..11 overwritten with 3
    }

    //
    //  Under the TRAP allocation policy with the TEST failure policy (this build), MINIMAL_STD_OUT_OF_MEMORY
    //      reported the failure and then dropped its fallback, so these containers carried on with a null node:
    //      avl_tree counted and constructed a node at nullptr, and the lists linked one in.
    //

    TEST(FailurePolicyTests, AvlTreeInsertOomTakesTheFallback)
    {
        using tree_type = minstd::avl_tree<uint32_t, uint32_t>;

        failing_allocator_type<tree_type::node_type> allocator;
        tree_type tree(allocator);

        auto result = tree.insert(1u, 10u);

        CHECK_FALSE(result.second);
        CHECK(result.first == tree.end());
        CHECK_EQUAL(0u, tree.size());
        CHECK(tree.empty());
        CHECK_EQUAL(1, g_failure_event.call_count);
    }

    TEST(FailurePolicyTests, ListPushFrontOomTakesTheFallback)
    {
        using list_type = minstd::list<uint32_t>;

        failing_allocator_type<list_type::node_type> allocator;
        list_type list(allocator);

        list.push_front(1u);

        CHECK(list.empty());
        CHECK_EQUAL(0u, list.size());
        CHECK_EQUAL(1, g_failure_event.call_count);
    }

    TEST(FailurePolicyTests, ForwardListPushFrontOomTakesTheFallback)
    {
        using list_type = minstd::forward_list<uint32_t>;

        failing_allocator_type<list_type::node_type> allocator;
        list_type list(allocator);

        list.push_front(1u);

        CHECK(list.empty());
        CHECK_EQUAL(1, g_failure_event.call_count);
    }
}
