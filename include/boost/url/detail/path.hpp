//
// Copyright (c) 2019 Vinnie Falco (vinnie.falco@gmail.com)
// Copyright (c) 2022 Alan de Freitas (alandefreitas@gmail.com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// Official repository: https://github.com/boostorg/url
//

#ifndef BOOST_URL_DETAIL_PATH_HPP
#define BOOST_URL_DETAIL_PATH_HPP

#include <boost/url/detail/config.hpp>
#include <boost/core/detail/string_view.hpp>
#include <boost/assert.hpp>
#include <cstring>

namespace boost {
namespace urls {
namespace detail {

// Return the number of characters at
// the front of the path that are reserved
inline
std::size_t
path_prefix(
    char const* p,
    std::size_t n) noexcept
{
    switch(n)
    {
    case 0:
        return 0;

    case 1:
        if(p[0] == '/')
            return 1;
        return 0;

    case 2:
        if(p[0] == '/')
            return 1;
        if( p[0] == '.' &&
            p[1] == '/')
            return 2;
        return 0;

    default:
        if(p[0] == '/')
        {
            if( p[1] == '.' &&
                p[2] == '/')
                return 3;
            return 1;
        }
        if( p[0] == '.' &&
            p[1] == '/')
            return 2;
        break;
    }
    return 0;
}

// VFALCO DEPRECATED
inline
std::size_t
path_prefix(
    core::string_view s) noexcept
{
    return path_prefix(
        s.data(), s.size());
}

// returns the number of adjusted
// segments based on the malleable prefix.
BOOST_URL_CXX14_CONSTEXPR_OR_INLINE
std::size_t
path_segments(
    core::string_view s,
    std::size_t nseg) noexcept
{
    switch(s.size())
    {
    case 0:
        BOOST_ASSERT(nseg == 0);
        return 0;

    case 1:
        BOOST_ASSERT(nseg == 1);
        if(s[0] == '/')
            return 0;
        return 1;

    case 2:
        if(s[0] == '/')
            return nseg;
        if( s[0] == '.' &&
            s[1] == '/')
        {
            BOOST_ASSERT(nseg > 1);
            return nseg - 1;
        }
        return nseg;

    default:
        if(s[0] == '/')
        {
            if( s[1] == '.' &&
                s[2] == '/')
            {
                BOOST_ASSERT(nseg > 1);
                return nseg - 1;
            }
            return nseg;
        }
        if( s[0] == '.' &&
            s[1] == '/')
        {
            BOOST_ASSERT(nseg > 1);
            return nseg - 1;
        }
        break;
    }
    return nseg;
}

// Trim reserved characters from
// the front of the path.
inline
core::string_view
clean_path(
    core::string_view s) noexcept
{
    s.remove_prefix(
        path_prefix(s));
    return s;
}

// Percent-encode the colons in the first
// segment of a path, in place.
//
// Each ':' before the first '/' becomes
// "%3A", uppercase as syntax-based
// normalization requires. Everything from
// the first '/' on is shifted right by
// `2 * colons` chars without changes, so
// colons in later segments stay as they are.
//
// The function does not allocate: the caller
// must already have made room for the
// `2 * colons` chars the encoding adds, right
// after the path.
//
// @par Example
// @code
// pn = 9, colons = 1
// before: "b:c/d:e/f" + 2 spare chars
// after:  "b%3Ac/d:e/f"
// @endcode
//
// @param p Start of the path. The range
// `[p, p + pn + 2 * colons)` must be writable.
//
// @param pn Length of the whole path as
// written, every segment and not only the
// first. It does not count the `2 * colons`
// spare chars after it, whose contents are
// ignored and overwritten.
//
// @param colons Number of ':' before the
// first '/', or before `p + pn` when the path
// has no '/'.
//
// @pre `colons` is the exact count. A smaller
// count writes before `p`.
//
// @post `[p, p + pn + 2 * colons)` holds the
// encoded path.
inline
void
encode_first_segment_colons(
    char* p,
    std::size_t pn,
    std::size_t colons) noexcept
{
    char* const end = p + pn;
    char* first_seg_end = p;
    while(first_seg_end != end &&
          *first_seg_end != '/')
        ++first_seg_end;
    // shift "/d..." right to the end
    std::size_t const growth = 2 * colons;
    std::memmove(
        first_seg_end + growth,
        first_seg_end,
        static_cast<std::size_t>(
            end - first_seg_end));
    // copy the first segment backwards,
    // expanding each colon
    char const* src = first_seg_end;
    char* dest = first_seg_end + growth;
    while(src != p)
    {
        --src;
        if(*src != ':')
        {
            *--dest = *src;
            continue;
        }
        *--dest = 'A';
        *--dest = '3';
        *--dest = '%';
    }
    BOOST_ASSERT(dest == p);
}

} // detail
} // urls
} // boost

#endif