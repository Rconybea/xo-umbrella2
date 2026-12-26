/** @file DSequenceExpr.test.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "init_expression2.hpp"
#include <xo/expression2/SequenceExpr.hpp>
#include <xo/expression2/Constant.hpp>
#include <xo/gc/X1Collector.hpp>
#include <xo/object2/Array.hpp>
#include <xo/object2/DInteger.hpp>
#include <xo/object2/number/IGCObject_DInteger.hpp>
#include <xo/alloc2/CollectorTypeRegistry.hpp>
#include <xo/facet/FacetRegistry.hpp>
#include <catch2/catch.hpp>

namespace ut {
    using xo::S_expression2_tag;
    using xo::scm::DSequenceExpr;
    using xo::scm::DConstant;
    using xo::scm::DArray;
    using xo::scm::DInteger;
    using xo::scm::AExpression;
    using xo::mm::CollectorTypeRegistry;
    using xo::mm::AAllocator;
    using xo::mm::ACollector;
    using xo::mm::AGCObject;
    using xo::mm::DX1Collector;
    using xo::mm::X1CollectorConfig;
    using xo::mm::ArenaConfig;
    using xo::facet::with_facet;
    using xo::facet::obj;
    using xo::InitEvidence;
    using xo::InitSubsys;

    static InitEvidence s_init = InitSubsys<S_expression2_tag>::require();

    /* DSequenceExpr holds its elements in a DArray that _make_empty hints at
     * capacity 8, so a sequence longer than that reallocates.  Nothing in the
     * tree reached that branch until now: the reader's sequences are short,
     * and the branch was copying from the destination array instead of the
     * source, which lost every element already stored
     */
    TEST_CASE("DSequenceExpr-push-back-grows", "[expression2][DSequenceExpr]")
    {
        REQUIRE(s_init.evidence());

        /* trigger set to the whole arena: this test holds the sequence in a
         * c++ local, which is not a gc root, so a collection here would
         * reclaim the subject
         */
        X1CollectorConfig cfg{
            .name_ = "dsequenceexpr_grow_test",
            .arena_config_ = ArenaConfig{
                .size_ = 65536,
                .store_header_flag_ = true},
            .object_types_z_ = 16384,
            .gc_trigger_v_{{65536, 65536}},
            .debug_flag_ = false,
        };

        DX1Collector gc(cfg);
        auto alloc = with_facet<AAllocator>::mkobj(&gc);
        auto coll = with_facet<ACollector>::mkobj(&gc);

        REQUIRE(CollectorTypeRegistry::instance().install_types(coll));

        /* 20 elements crosses the growth path twice: 8 -> 16 -> 32 */
        constexpr long c_n = 20;

        DSequenceExpr * seq = DSequenceExpr::_make_empty(alloc);

        REQUIRE(seq);
        REQUIRE(seq->size() == 0);

        for (long i = 0; i < c_n; ++i) {
            INFO(i);

            seq->push_back(alloc,
                           obj<AExpression>
                           (DConstant::make(alloc,
                                            DInteger::box<AGCObject>(alloc, 100 + i))));

            REQUIRE(seq->size() == static_cast<DArray::size_type>(i + 1));
        }

        /* every element survived both reallocations, in order */
        for (long i = 0; i < c_n; ++i) {
            INFO(i);

            auto k = obj<AExpression,DConstant>::from((*seq)[i]);

            REQUIRE(k);

            auto n = obj<AGCObject,DInteger>::from(k->value());

            REQUIRE(n);
            REQUIRE(n->value() == 100 + i);
        }
    }
}

/* end DSequenceExpr.test.cpp */
