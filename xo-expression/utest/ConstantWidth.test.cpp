/** @file ConstantWidth.test.cpp
 *
 *  A Constant's valuetype answers the width predicates the readers gate
 *  arithmetic on -- xo-reader/src/reader/progress_xs.cpp tests
 *  `lhs_->valuetype()->is_i64() && rhs_->valuetype()->is_i64()` at 14 sites
 *  before lowering to Apply::make_cmp_*_i64.
 *
 *  Constant<long> is the case that used to fail: is_i64() asked type identity
 *  against std::int64_t, which names 'long long' on darwin, so a reflected
 *  'long' operand was rejected as a type error here while an int64_t one was
 *  accepted -- and vice versa on linux.  See
 *  .xo-backlog/xo-reflect/issues/10.
 *
 *  Expectations are derived from sizeof, not written per spelling: on an ABI
 *  where long is 4 bytes it is an i32 operand, and that is correct.
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "xo/expression/Constant.hpp"
#include <catch2/catch.hpp>
#include <cstdint>

namespace xo {
    using xo::scm::Constant;
    using xo::reflect::TypeDescr;

    namespace ut {
        namespace {
            /** the predicate pair a reader gate evaluates, for a Constant<T> **/
            template <typename T>
            void check_constant_width(T value) {
                TypeDescr td = Constant<T>::make(value)->valuetype();

                INFO(xo::reflect::type_name<T>());

                REQUIRE(td->size() == sizeof(T));
                REQUIRE(td->is_i64() == (sizeof(T) == 8));
                REQUIRE(td->is_i32() == (sizeof(T) == 4));
            } /*check_constant_width*/
        } /*namespace*/

        /* every signed-integer Constant presents by its width, whichever
         * builtin std::int64_t happens to name on this host
         */
        TEST_CASE("constant-width-signed-integers", "[expression][numeric]") {
            check_constant_width<long>(1L);
            check_constant_width<long long>(1LL);
            check_constant_width<std::int64_t>(1);
            check_constant_width<int>(1);
            check_constant_width<std::int32_t>(1);
        }

        /* the operands a reader lowers to cmp_*_i64 agree, whichever spelling
         * reached the gate -- this is the end-to-end form of issues/10
         */
        TEST_CASE("constant-width-i64-operands-agree", "[expression][numeric]") {
            if constexpr (sizeof(long) == 8 && sizeof(long long) == 8) {
                TypeDescr lhs = Constant<long>::make(1L)->valuetype();
                TypeDescr rhs = Constant<long long>::make(1LL)->valuetype();

                REQUIRE(lhs != rhs);            /* distinct types ... */
                REQUIRE(lhs->is_i64());         /* ... one i64 question */
                REQUIRE(rhs->is_i64());
            }
        }
    } /*namespace ut*/
} /*namespace xo*/

/* end ConstantWidth.test.cpp */
