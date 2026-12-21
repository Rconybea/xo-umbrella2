/** @file NumericKind.test.cpp
 *
 *  representational predicates -- numeric_kind(), is_i32/i64/i128, is_f64.
 *  See .xo-backlog/xo-reflect/issues/10.
 *
 *  The width-named predicates follow the WIDTH, never the spelling.  Every
 *  expectation here is derived from sizeof(T), so the same assertions hold on
 *  LP64 (where long and long long are both 8 bytes, hence both i64), on LLP64
 *  (where long is 4, hence i32) and on ILP32.  Asserting "long is i64" would
 *  record this host's ABI as if it were universal -- the same mistake as
 *  asking is_native<std::int64_t>, which is what issues/10 fixed.
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "xo/reflect/Reflect.hpp"
#include <xo/reflectutil/type_name.hpp>
#include <catch2/catch.hpp>
#include <cstdint>
#include <string>

/* Reflecting a 128-bit type needs 'typeinfo for __int128' (_ZTIn) at link
 * time, because EstablishTypeDescr::establish<T>() takes &typeid(T).
 *
 * Measured on roly-laptop-26 (clang 18.1.8 / libc++ 18.1.8, arm64 darwin,
 * 2026-12-21): libc++abi.1.0.dylib DOES export __ZTIn, but libc++.1.0.dylib
 * does not re-export it and the clang driver puts only -lc++ on the link
 * line -- so the reference goes unresolved unless -lc++abi is added.  With
 * it, typeid(__int128).name() links and prints 'n'.
 *
 * The condition is therefore about the link line, which no macro can see.
 * This is a proxy: exclude libc++, the one configuration measured to fail,
 * and nothing else.  It is deliberately NOT 'only libstdc++' -- that would
 * also exclude a libc++ build that does link -lc++abi.  Unverified on
 * gcc/libstdc++; narrow it there.  See .xo-backlog/xo-reflect/issues/10.
 */
#if defined(__SIZEOF_INT128__) && !defined(_LIBCPP_VERSION)
#  define XO_UTEST_HAVE_INT128_RTTI 1
#endif

namespace xo {
    using xo::reflect::NumericKind;
    using xo::reflect::Reflect;
    using xo::reflect::TypeDescr;

    namespace ut {
        namespace {
            /** a signed integer of T's width, and nothing else **/
            template <typename T>
            void check_signed_integer() {
                TypeDescr td = Reflect::require<T>();

                INFO(xo::reflect::type_name<T>());

                REQUIRE(td->numeric_kind() == NumericKind::nk_signed_integer);
                REQUIRE(td->size() == sizeof(T));

                REQUIRE(td->is_i32() == (sizeof(T) == 4));
                REQUIRE(td->is_i64() == (sizeof(T) == 8));
                REQUIRE(td->is_i128() == (sizeof(T) == 16));
                REQUIRE(!td->is_f64());
            } /*check_signed_integer*/

            /** an unsigned integer: answers none of the signed predicates **/
            template <typename T>
            void check_unsigned_integer() {
                TypeDescr td = Reflect::require<T>();

                INFO(xo::reflect::type_name<T>());

                REQUIRE(td->numeric_kind() == NumericKind::nk_unsigned_integer);
                REQUIRE(td->size() == sizeof(T));

                REQUIRE(!td->is_i32());
                REQUIRE(!td->is_i64());
                REQUIRE(!td->is_i128());
                REQUIRE(!td->is_f64());
            } /*check_unsigned_integer*/

            /** a floating-point type of T's width **/
            template <typename T>
            void check_floating_point() {
                TypeDescr td = Reflect::require<T>();

                INFO(xo::reflect::type_name<T>());

                REQUIRE(td->numeric_kind() == NumericKind::nk_floating_point);
                REQUIRE(td->size() == sizeof(T));

                REQUIRE(td->is_f64() == (sizeof(T) == 8));

                REQUIRE(!td->is_i32());
                REQUIRE(!td->is_i64());
                REQUIRE(!td->is_i128());
            } /*check_floating_point*/

            /** @p expect_kind, and no width predicate whatever its size **/
            template <typename T>
            void check_no_width_predicate(NumericKind expect_kind) {
                TypeDescr td = Reflect::require<T>();

                INFO(xo::reflect::type_name<T>());

                REQUIRE(td->numeric_kind() == expect_kind);

                REQUIRE(!td->is_i32());
                REQUIRE(!td->is_i64());
                REQUIRE(!td->is_i128());
                REQUIRE(!td->is_f64());
            } /*check_no_width_predicate*/
        } /*namespace*/

        TEST_CASE("numeric-kind-signed-integers", "[reflect][numeric]") {
            check_signed_integer<signed char>();
            check_signed_integer<short>();
            check_signed_integer<int>();
            check_signed_integer<long>();
            check_signed_integer<long long>();
            /* the typedefs alias one of the above; included because they are
             * what callers write
             */
            check_signed_integer<std::int32_t>();
            check_signed_integer<std::int64_t>();

#ifdef XO_UTEST_HAVE_INT128_RTTI
            /* the only is_i128() positive case: guarded because reflecting it
             * emits a typeinfo reference this toolchain may not resolve
             */
            check_signed_integer<__int128>();
#endif
        }

        TEST_CASE("numeric-kind-unsigned-integers", "[reflect][numeric]") {
            check_unsigned_integer<unsigned char>();
            check_unsigned_integer<unsigned short>();
            check_unsigned_integer<unsigned int>();
            check_unsigned_integer<unsigned long>();
            check_unsigned_integer<unsigned long long>();
            check_unsigned_integer<std::uint64_t>();
            check_unsigned_integer<std::size_t>();

#ifdef XO_UTEST_HAVE_INT128_RTTI
            check_unsigned_integer<unsigned __int128>();
#endif
        }

        TEST_CASE("numeric-kind-floating-point", "[reflect][numeric]") {
            check_floating_point<float>();
            check_floating_point<double>();
            /* long double is binary64 on arm64 darwin and wider on x86-64, so
             * is_f64() differs by target -- deliberately, since the question
             * is the representation and not which type 'double' names
             */
            check_floating_point<long double>();
        }

        /* bool and the character types are integral, but must never answer a
         * width predicate: bool is not an integer here, and char's signedness
         * is implementation-defined (signed on x86-64, unsigned on ARM linux),
         * so admitting either would make is_i8() host-dependent
         */
        TEST_CASE("numeric-kind-bool-and-characters", "[reflect][numeric]") {
            check_no_width_predicate<bool>(NumericKind::nk_boolean);

            check_no_width_predicate<char>(NumericKind::nk_character);
            check_no_width_predicate<wchar_t>(NumericKind::nk_character);
            check_no_width_predicate<char16_t>(NumericKind::nk_character);
            check_no_width_predicate<char32_t>(NumericKind::nk_character);
        }

        TEST_CASE("numeric-kind-non-numeric", "[reflect][numeric]") {
            check_no_width_predicate<std::string>(NumericKind::nk_not_numeric);
            check_no_width_predicate<int *>(NumericKind::nk_not_numeric);
        }

        /* the bug issues/10 fixed: int64_t names one of long / long long, and
         * the other answered false despite an identical representation.  Each
         *8-byte signed builtin answers is_i64(), whichever one the typedef
         * happens to name here
         */
        TEST_CASE("numeric-kind-i64-ignores-spelling", "[reflect][numeric]") {
            REQUIRE(Reflect::require<std::int64_t>()->is_i64());

            if constexpr (sizeof(long) == 8)
                REQUIRE(Reflect::require<long>()->is_i64());

            if constexpr (sizeof(long long) == 8)
                REQUIRE(Reflect::require<long long>()->is_i64());

            /* and distinct TypeDescrs: the table keys on type identity, which
             * is why asking identity could not answer a width question
             */
            REQUIRE(Reflect::require<long>() != Reflect::require<long long>());
        }
    } /*namespace ut*/
} /*namespace xo*/

/* end NumericKind.test.cpp */
