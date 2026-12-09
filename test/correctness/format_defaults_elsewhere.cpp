// Copyright 2026 Stephan Friedl. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

//  The formatting defaults as a second file sees them, for format_test.cpp to compare with its own

#include <format_formatters>

namespace format_defaults_elsewhere
{
    template <typename T>
    using default_for = fmt_formatters::default_format<T, minstd::arg_format_options>;

    const minstd::arg_format_options &integer()
    {
        return default_for<const int32_t>::format();
    }

    const minstd::arg_format_options &floating_point()
    {
        return default_for<const double>::format();
    }

    const minstd::arg_format_options &string()
    {
        return default_for<const char *>::format();
    }

    const minstd::arg_format_options &pointer()
    {
        return default_for<const void *>::format();
    }
}
