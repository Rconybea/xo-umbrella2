/** @file NumericKind.hpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#pragma once

#include <type_traits>

namespace xo {
    namespace reflect {
        /** @brief what a type's representation is, for numeric predicates
         *
         *  Paired with TypeDescrBase::size(), this answers questions of the
         *  form "a signed integer, 8 bytes wide" -- see
         *  TypeDescrBase::is_i64().  Asking instead whether a type *is*
         *  std::int64_t answers a different question: int64_t names 'long'
         *  on linux/libstdc++ and 'long long' on darwin, and those are
         *  distinct types with identical representation, so a predicate
         *  built on identity misses whichever spelling the host did not
         *  choose (.xo-backlog/xo-reflect/issues/10).
         *
         *  bool and the character types get kinds of their own rather than
         *  joining the integers.  bool is integral but is not an integer
         *  here; and char's signedness is implementation-defined (signed on
         *  x86-64, unsigned on ARM linux), so letting it count as an
         *  integer would make is_i8() answer differently per host -- the
         *  very thing these kinds exist to prevent.
         **/
        enum class NumericKind {
            /** not a number: structs, pointers, enums, void, functions,
             *  references
             **/
            nk_not_numeric,
            /** signed char, short, int, long, long long, __int128 **/
            nk_signed_integer,
            /** unsigned char, unsigned short, unsigned int, unsigned long,
             *  unsigned long long, unsigned __int128
             **/
            nk_unsigned_integer,
            /** bool, alone **/
            nk_boolean,
            /** char, wchar_t, char8_t, char16_t, char32_t: integral, but
             *  with host-dependent signedness
             **/
            nk_character,
            /** float, double, long double **/
            nk_floating_point,
        };

        const char * numeric_kind_descr(NumericKind x);

        /** @brief the NumericKind of @tparam T
         *
         *  categorize different native types that also
         *  have arithmetic support: signed/unsigned integers,
         *  floating-point types, char types, boolean type.
         *
         *  Top-level cv-qualifiers do not change a representation, so they
         *  are stripped first.
         **/
        template <typename T>
        constexpr NumericKind
        numeric_kind_of()
        {
            using U = std::remove_cv_t<T>;

            if constexpr (std::is_same_v<U, bool>) {
                return NumericKind::nk_boolean;
            } else if constexpr (std::is_same_v<U, char>
                                 || std::is_same_v<U, wchar_t>
                                 || std::is_same_v<U, char8_t>
                                 || std::is_same_v<U, char16_t>
                                 || std::is_same_v<U, char32_t>)
            {
                /* note: signed char and unsigned char are NOT here -- they
                 * are the explicit 8-bit integer spellings, and their
                 * signedness is fixed
                 */
                return NumericKind::nk_character;
            } else if constexpr (std::is_floating_point_v<U>) {
                return NumericKind::nk_floating_point;
            } else if constexpr (std::is_integral_v<U>) {
                /* __int128 lands here on a toolchain that calls it integral
                 * (libc++ keys that on __SIZEOF_INT128__, not on GNU mode),
                 * and in nk_not_numeric on one that does not
                 */
                return (std::is_signed_v<U>
                        ? NumericKind::nk_signed_integer
                        : NumericKind::nk_unsigned_integer);
            } else {
                return NumericKind::nk_not_numeric;
            }
        } /*numeric_kind_of*/
    } /*namespace reflect*/
} /*namespace xo*/

/* end NumericKind.hpp */
