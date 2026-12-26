/** @file DCaptureExpr.test.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "init_expression2.hpp"
#include <xo/expression2/CaptureExpr.hpp>
#include <xo/gc/X1Collector.hpp>
#include <xo/stringtable2/StringTable.hpp>
#include <xo/alloc2/CollectorTypeRegistry.hpp>
#include <xo/printable2/Printable.hpp>
#include <xo/indentlog2/print/toppstr.hpp>
#include <xo/facet/FacetRegistry.hpp>
#include <catch2/catch.hpp>
#include <string>

namespace ut {
    using xo::S_expression2_tag;
    using xo::scm::DCaptureExpr;
    using xo::scm::DUniqueString;
    using xo::scm::StringTable;
    using xo::scm::AExpression;
    using xo::scm::exprtype;
    using xo::mm::CollectorTypeRegistry;
    using xo::mm::AAllocator;
    using xo::mm::ACollector;
    using xo::mm::AGCObject;
    using xo::mm::DX1Collector;
    using xo::mm::X1CollectorConfig;
    using xo::mm::ArenaConfig;
    using xo::print::APrintable;
    using xo::facet::with_facet;
    using xo::facet::obj;
    using xo::pp::PpConfig;
    using xo::pp::toppstr;
    using xo::InitEvidence;
    using xo::InitSubsys;

    static InitEvidence s_init = InitSubsys<S_expression2_tag>::require();

    namespace {
        /** a collector sized for a handful of expressions **/
        X1CollectorConfig capture_test_config(const char * name) {
            return X1CollectorConfig{
                .name_ = name,
                .arena_config_ = ArenaConfig{
                    .size_ = 16384,
                    .store_header_flag_ = true},
                .object_types_z_ = 16384,
                .gc_trigger_v_{{16384, 16384}},
                .debug_flag_ = false,
            };
        }
    } /*namespace*/

    TEST_CASE("DCaptureExpr-construct", "[expression2][DCaptureExpr]")
    {
        REQUIRE(s_init.evidence());

        X1CollectorConfig cfg = capture_test_config("dcaptureexpr_construct");
        DX1Collector gc(cfg);
        auto alloc = with_facet<AAllocator>::mkobj(&gc);
        auto coll = with_facet<ACollector>::mkobj(&gc);

        REQUIRE(CollectorTypeRegistry::instance().install_types(coll));

        StringTable table{1024};
        const DUniqueString * k = table.intern("k");

        auto expr = DCaptureExpr::make(alloc, k);

        REQUIRE(expr.data());
        REQUIRE(expr.data()->name() == k);
        REQUIRE(expr.data()->extype() == exprtype::capture);

        /* the value of a capture is whatever resumes its continuation, so it is
         * unresolved here -- the TypeRef carries a type variable, not a type
         */
        REQUIRE(expr.data()->valuetype() == nullptr);

        /* the facets must be reachable THROUGH THE REGISTRY, not merely by the
         * obj<APrintable,DCaptureExpr> ctor, which binds the impl statically.
         * An enclosing expression's pretty() converts its children this way --
         * see DPromptExpr::pretty -- so a missing register_impl shows up here
         * and nowhere else
         */
        auto as_printable
            = xo::facet::FacetRegistry::instance().variant<APrintable,
                                                           AExpression>(expr);

        REQUIRE(as_printable);

        auto as_gco
            = xo::facet::FacetRegistry::instance().variant<AGCObject,
                                                           AExpression>(expr);

        REQUIRE(as_gco);
    }

    /* make_empty() is what a parser scaffolds before it has seen the name */
    TEST_CASE("DCaptureExpr-make-empty", "[expression2][DCaptureExpr]")
    {
        REQUIRE(s_init.evidence());

        X1CollectorConfig cfg = capture_test_config("dcaptureexpr_empty");
        DX1Collector gc(cfg);
        auto alloc = with_facet<AAllocator>::mkobj(&gc);
        auto coll = with_facet<ACollector>::mkobj(&gc);

        REQUIRE(CollectorTypeRegistry::instance().install_types(coll));

        DCaptureExpr * expr = DCaptureExpr::_make_empty(alloc);

        REQUIRE(expr);
        REQUIRE(expr->name() == nullptr);
        REQUIRE(expr->extype() == exprtype::capture);

        /* and rendering one does not reach through the null name */
        const std::string s = toppstr(PpConfig::scratch_plain(200),
                                      obj<APrintable,DCaptureExpr>(expr));

        REQUIRE(s.find("DCaptureExpr") != std::string::npos);
    }

    /* the name must render as TEXT.  Handing field() the DUniqueString *
     * prints a raw address instead -- measured, see
     * .xo-backlog/xo-interpreter2/issues/01 -- and that defect is invisible
     * to a test that only checks the render is non-empty
     */
    TEST_CASE("DCaptureExpr-renders-name-as-text", "[expression2][DCaptureExpr]")
    {
        REQUIRE(s_init.evidence());

        X1CollectorConfig cfg = capture_test_config("dcaptureexpr_render");
        DX1Collector gc(cfg);
        auto alloc = with_facet<AAllocator>::mkobj(&gc);
        auto coll = with_facet<ACollector>::mkobj(&gc);

        REQUIRE(CollectorTypeRegistry::instance().install_types(coll));

        StringTable table{1024};

        DCaptureExpr * expr = DCaptureExpr::_make(alloc, table.intern("kont"));

        REQUIRE(expr);

        const std::string s = toppstr(PpConfig::scratch_plain(200),
                                      obj<APrintable,DCaptureExpr>(expr));

        INFO(s);

        REQUIRE(s.find("DCaptureExpr") != std::string::npos);
        REQUIRE(s.find("\"kont\"") != std::string::npos);

        /* no pointer anywhere in the render.  The :id of the TypeRef's type
         * variable is a quoted NAME, not a number, so nothing legitimate here
         * is hex
         */
        REQUIRE(s.find("0x") == std::string::npos);
    }
}

/* end DCaptureExpr.test.cpp */
