// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

//  A result that is ignored is a compile error with -Werror=unused-result.  Cast it to void to discard it on purpose.

#include <expected>
#include <memory>
#include <result>

#include <stdint.h>

namespace
{
    enum class code : uint32_t
    {
        SUCCESS = 0,
        FAILED,
    };

    struct information
    {
        uint32_t detail_;
    };

    uint32_t referent = 0;

    minstd::expected<uint32_t, code> make_expected() { return 1U; }
    minstd::expected<void, code> make_void_expected() { return {}; }
    minstd::status_result<code> make_status() { return {}; }
    minstd::simple_result make_simple() { return {}; }
    minstd::value_result<code, uint32_t> make_value() { return 1U; }
    minstd::value_result_with_error_info<code, uint32_t, information> make_value_with_info() { return 1U; }
    minstd::reference_result<code, uint32_t> make_reference() { return referent; }
    minstd::pointer_result<code, uint32_t> make_pointer() { return minstd::unexpected(code::FAILED); }
}

void use_results()
{
    (void)make_expected();
    (void)make_void_expected();
    (void)make_status();
    (void)make_simple();
    (void)make_value();
    (void)make_value_with_info();
    (void)make_reference();
    (void)make_pointer();
    (void)make_expected().and_then([](uint32_t) { return make_value(); });

#if CASE == 1   //  expect: nodiscard
    make_expected();
#endif
#if CASE == 2   //  expect: nodiscard
    make_void_expected();
#endif
#if CASE == 3   //  expect: nodiscard
    make_status();
#endif
#if CASE == 4   //  expect: nodiscard
    make_simple();
#endif
#if CASE == 5   //  expect: nodiscard
    make_value();
#endif
#if CASE == 6   //  expect: nodiscard
    make_value_with_info();
#endif
#if CASE == 7   //  expect: nodiscard
    make_reference();
#endif
#if CASE == 8   //  expect: nodiscard
    make_pointer();
#endif
#if CASE == 9   //  expect: nodiscard
    make_expected().and_then([](uint32_t) { return make_value(); });
#endif
#if CASE == 10  //  expect: nodiscard
    make_expected().transform([](uint32_t value) { return value + 1U; });
#endif
}
