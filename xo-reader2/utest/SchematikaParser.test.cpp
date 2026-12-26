/** @file SchematikaParser.test.cpp
 *
 *  @author Roland Conybeare, Jan 2026
 **/

#include <xo/reader2/DDefineSsm.hpp>
#include <xo/reader2/DExpectExprSsm.hpp>
#include <xo/reader2/DefineSsm.hpp>
#include <xo/reader2/SchematikaParser.hpp>
#include <xo/reader2/init_reader2.hpp>
#include <xo/expression2/ApplyExpr.hpp>
#include <xo/expression2/Constant.hpp>
#include <xo/expression2/DefineExpr.hpp>
#include <xo/expression2/IfElseExpr.hpp>
#include <xo/expression2/PromptExpr.hpp>
#include <xo/expression2/PerformExpr.hpp>
#include <xo/expression2/LambdaExpr.hpp>
#include <xo/expression2/CaptureExpr.hpp>
#include <xo/expression2/SequenceExpr.hpp>
#include <xo/expression2/VarRef.hpp>
#include <xo/procedure2/Primitive_gco_2_gco_gco.hpp>
#include <xo/gc/X1Collector.hpp>
#include <xo/gc/init_gc.hpp>
#include <xo/object2/Float.hpp>
#include <xo/object2/Integer.hpp>
#include <xo/object2/List.hpp>
#include <xo/stringtable2/String.hpp>
#include <xo/alloc2/Arena.hpp>
#include <xo/alloc2/CollectorTypeRegistry.hpp>
#include <xo/facet/TypeRegistry.hpp>
#include <xo/indentlog2/print/tostr.hpp>
#include <xo/ppsink/scope.hpp>
#include <xo/ppsink/scope_macros.hpp>
#include <catch2/catch.hpp>

namespace xo {
    using xo::pp::scope;
    using xo::pp::xtag;
    using xo::pp::tostr;
    using xo::scm::ParserConfig;
    using xo::scm::DSchematikaParser;

    using xo::scm::AExpression;
    using xo::scm::DDefineExpr;
    using xo::scm::DIfElseExpr;
    using xo::scm::DPromptExpr;
    using xo::scm::DPerformExpr;
    using xo::scm::DLambdaExpr;
    using xo::scm::DCaptureExpr;
    using xo::scm::DSequenceExpr;
    using xo::scm::DApplyExpr;
    using xo::scm::DVarRef;
    using xo::scm::DConstant;

    using xo::scm::Token;
    using xo::scm::DPrimitive_gco_2_gco_gco;
    using xo::scm::DList;
    using xo::scm::DString;
    using xo::scm::DFloat;
    using xo::scm::DInteger;

    using xo::facet::FacetRegistry;

    using xo::mm::ArenaConfig;
    using xo::mm::AAllocator;
    using xo::mm::ACollector;
    using xo::mm::AGCObject;
    using xo::mm::DArena;
    using xo::mm::DX1Collector;
    using xo::mm::Generation;
    using xo::mm::X1CollectorConfig;
    using xo::mm::CollectorTypeRegistry;
    using xo::mm::MemorySizeInfo;
    using xo::flatstring;

    static InitEvidence s_init = (InitSubsys<S_reader2_tag>::require()
                                  ^ InitSubsys<S_gc_tag>::require());

    namespace ut {
        struct ParserFixture {
            ParserFixture(const ArenaNameStr & testname,
                          bool gc_flag,
                          bool debug_flag)
            {
                this->aux_arena_
                    = std::move(DArena(ArenaConfig()
                                       .with_name(testname)
                                       .with_size(64 * 1024)
                                       .with_store_header_flag(true)));
                obj<AAllocator,DArena> aux_mm(&aux_arena_);

                if (gc_flag) {
                    X1CollectorConfig x1_config
                        = (X1CollectorConfig()
                           .with_name("gc")
                           .with_size(32 * 1024)
                           .with_debug_flag(debug_flag)
                           .with_sanitize_flag(true));

                    dp<DX1Collector> expr_x1_dp
                        = dp<DX1Collector>::make(aux_mm, x1_config);

                    this->expr_mm_
                        = obj<AAllocator,DX1Collector>(expr_x1_dp.release());

                    obj<ACollector> gc = expr_mm_.to_facet<ACollector>();

                    CollectorTypeRegistry::instance().install_types(gc);
                } else {
                    ArenaConfig arena_config
                        = (ArenaConfig().with_name(flatstring("expr"))
                                    .with_size(16 * 1024)
                                    .with_store_header_flag(true));

                    dp<DArena> expr_arena_dp
                        = dp<DArena>::make(aux_mm, arena_config);

                    this->expr_mm_
                        = obj<AAllocator,DArena>(expr_arena_dp.release());

                }

                ParserConfig cfg;
                {
                    cfg.parser_arena_config_.size_ = 16 * 1024;
                    /* editor bait: symbol table */
                    cfg.symtab_var_config_.hint_max_capacity_ = 128;
                    cfg.symtab_types_config_.hint_max_capacity_ = 64;
                    cfg.max_stringtable_capacity_ = 512;
                    cfg.debug_flag_ = false;
                }

                this->parser_
                    = DSchematikaParser::make(aux_mm, cfg, expr_mm_, aux_mm);
                this->parser_gco_ = parser_;

                if (gc_flag) {
                    obj<ACollector> gc = expr_mm_.to_facet<ACollector>();

                    if (gc) {
                        gc.add_gc_root_poly(&parser_gco_);
                    }

                    // Also add parser itself as a global.
                    // SchematikaParser is a snowflake GCObject:
                    // it only supports the AGCObject forward_children() method
                    //
                }

                this->gc_flag_ = gc_flag;
                this->debug_flag_ = debug_flag;
            }

            ParserFixture(const ParserFixture & other) = delete;
            ParserFixture(const ParserFixture && other) = delete;

            ~ParserFixture() {
                // destroy allocator
                expr_mm_._drop();
                // destroy parser (reminder: was allocated from aux_arena_)
                parser_._drop();
            }

            bool log_memory_layout(scope * p_log) {
                using xo::facet::TypeRegistry;
                using xo::mm::MemorySizeDetail;

                auto visitor = [this, p_log](const MemorySizeInfo & info) {
                    *p_log && (*p_log)(xtag("name",   info.resource_name_),
                                       xtag("used",   info.used_),
                                       xtag("alloc",  info.allocated_),
                                       xtag("commit", info.committed_),
                                       xtag("resv",   info.reserved_));

                    if (*p_log && debug_mm_detail_ && info.detail_) {
                        (*p_log)("detail",
                                 xtag("n", (*info.detail_)[0].n_alloc_),
                                 xtag("z", (*info.detail_)[0].z_alloc_));

                        for (size_t i = 1; i < info.detail_->size(); ++i) {
                            const MemorySizeDetail & d = (*info.detail_)[i];

                            if (d.tseq_.is_sentinel())
                                break;

                            char buf[40];
                            snprintf(buf, sizeof(buf), "[%lu]", i);

                            (*p_log)(buf,
                                     xtag("tseq",d.tseq_),
                                     xtag("type", TypeRegistry::id2name(d.tseq_)),
                                     xtag("n", d.n_alloc_),
                                     xtag("z", d.z_alloc_));
                        }
                    }
                };

                aux_arena_.visit_pools(visitor);
                FacetRegistry::instance().visit_pools(visitor);
                TypeRegistry::instance().visit_pools(visitor);
                expr_mm_.visit_pools(visitor);
                parser_->visit_pools(visitor);

                return true;
            }

            DArena aux_arena_;
            /** allocator for parsed schematika expressions **/
            obj<AAllocator> expr_mm_;
            obj<AGCObject,DSchematikaParser> parser_;
            /** parser_ as variant gco, to sastify Collector.add_gc_root_poly() **/
            obj<AGCObject> parser_gco_;
            bool gc_flag_ = false;
            bool debug_flag_ = false;
            bool debug_mm_detail_ = false;
        };

        void
        utest_tokenizer_loop(ParserFixture * fixture,
                             std::vector<Token> & tk_v,
                             bool debug_flag)
        {
            scope log(XO_DEBUG_(debug_flag));

            obj<ACollector> expr_gc
                = fixture->expr_mm_.try_to_facet<ACollector>();

            size_t i_tk = 0;
            size_t n_tk = tk_v.size();

            for (const auto & tk : tk_v) {
                INFO(tostr(xtag("i_tk", i_tk),
                           xtag("tk", tk)));

                auto & result = fixture->parser_->on_token(tk);

                log && log("after token",
                           xtag("i_tk", i_tk), xtag("tk", tk));
                log && log(xtag("parser", fixture->parser_.data()));
                log && log(xtag("result", result));

                if (i_tk + 1 < n_tk) {
                    REQUIRE(fixture->parser_->has_incomplete_expr() == true);
                    REQUIRE(!result.is_error());
                    REQUIRE(result.is_incomplete());
                } else {
                    /* last token in tk_v[] */

                    REQUIRE(fixture->parser_->has_incomplete_expr() == false);
                    REQUIRE(!result.is_error());
                    REQUIRE(result.is_expression());
                    REQUIRE(result.result_expr());
                }

                ++i_tk;

                // for this test: invoke full collection after each token
                if (fixture->gc_flag_) {
                    REQUIRE(expr_gc);

                    expr_gc.request_gc(Generation(2));
                }
            }
        }

        TEST_CASE("SchematikaParser-ctor", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr bool c_debug_flag = false;
            scope log(XO_DEBUG_(c_debug_flag), xtag("test", testname));

            ParserFixture fixture(ArenaNameStr::concat(testname), false /*!gc*/, c_debug_flag);
            auto parser = fixture.parser_;

            REQUIRE(parser->debug_flag() == false);
            REQUIRE(parser->is_at_toplevel() == true);

            // baseline:
            //   SchematikaParser-ctor :used 1408
            //   facets-ctl            :used 73    // facet hashtable
            //   facets-slots          :used 1168  // facet hashtable
            //   expr                  :used 2056
            //   [1] :type xo::scm::DArray :n 1 :z 2056 // DArray of DUniqueString*
            //   [2] :type ? :n 1 : z 16
            //   strings               :used 0
            //   stringkeys-ctl        :used 0
            //   strinkeys-slots       :used 0
            //   parser-arena          :used 0
            //   global-symtab-ctl     :used 0
            //   global-symtab-slots   :used 0

            log && fixture.log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-begin-interactive",
                  "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr bool c_debug_flag = false;
            scope log(XO_DEBUG_(c_debug_flag), xtag("test", testname));

            ParserFixture fixture(ArenaNameStr::concat(testname), false /*!gc*/, c_debug_flag);
            auto parser = fixture.parser_;

            parser->begin_interactive_session();

            // after begin_interactive_session, parser has toplevel exprseq
            // but is still "at toplevel" in the sense of ready for input
            REQUIRE(parser->has_incomplete_expr() == false);

            log && fixture.log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-begin-batch", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr bool c_debug_flag = false;
            scope log(XO_DEBUG_(c_debug_flag), xtag("test", testname));

            ParserFixture fixture(ArenaNameStr::concat(testname), false /*!gc*/, c_debug_flag);
            auto parser = fixture.parser_;

            parser->begin_batch_session();

            // after begin_translation_unit, parser has toplevel exprseq
            // but is still "at toplevel" in the sense of ready for input
            REQUIRE(parser->has_incomplete_expr() == false);

            log && fixture.log_memory_layout(&log);
        }

        namespace {
            void
            test_batch_def(ParserFixture * fixture)
            {
                scope log(XO_DEBUG_(fixture->debug_flag_));

                auto parser = fixture->parser_;

                parser->begin_batch_session();

                /**  Walkthrough parsing input equivalent to:
                 *
                 *     def foo : f64 = 3.141593 ;
                 *
                 **/

                std::vector<Token> tk_v{
                    Token::def_token(),
                    Token::symbol_token("foo"),
                    Token::colon_token(),
                    Token::symbol_token("f64"),
                    Token::singleassign_token(),
                    Token::f64_token("3.141593"),
                    Token::semicolon_token(),
                };

                utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

                const auto & result = parser->result();
                {
                    auto expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                    REQUIRE(expr);
                }

                log && fixture->log_memory_layout(&log);
            }

            void
            test_driver(const std::string & testname,
                        std::function<void (ParserFixture *)> test_subject,
                        std::array<bool, 2> debug_flag_v)
            {
                scope log(XO_DEBUG_(debug_flag_v[0] || debug_flag_v[1]),
                      xtag("test", testname));

                /* phase=0 arena, no gc
                 * phase=1 x1 collector
                 */
                for (int phase = 0; phase < 2; ++phase)
                    {
                        log && log(xtag("phase", phase));

                        ParserFixture fixture(ArenaNameStr::concat(testname), phase == 1 /*gc*/, debug_flag_v[phase]);

                        test_subject(&fixture);
                    }
            }
        }

        TEST_CASE("SchematikaParser-batch-def", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_batch_def,
                        c_debug_flag_v);
        }

        namespace {
            void
            test_batch_deftype(ParserFixture * fixture)
            {
                scope log(XO_DEBUG_(fixture->debug_flag_));

                auto parser = fixture->parser_;

                parser->begin_batch_session();

                /**  Walkthrough parsing input equivalent to:
                 *
                 *     deftype foo :: f64;
                 **/

                std::vector<Token> tk_v{
                    Token::deftype_token(),
                    Token::symbol_token("foo"),
                    Token::doublecolon_token(),
                    Token::symbol_token("f64"),
                    Token::semicolon_token(),
                };

                utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

                const auto & result = parser->result();
                {
                    // placeholder for form's sake.
                    // deftype doesn't actuallly produce any executable content

                    auto expr = obj<AExpression,DConstant>::from(result.result_expr());
                    REQUIRE(expr);
                }

                log && fixture->log_memory_layout(&log);
            }
        }

        TEST_CASE("SchematikaParser-batch-deftype", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_batch_deftype,
                        c_debug_flag_v);
        }

        namespace {
            void
            test_batch_deftype2(ParserFixture * fixture)
            {
                scope log(XO_DEBUG_(fixture->debug_flag_));

                auto parser = fixture->parser_;

                parser->begin_batch_session();

                /**  Walkthrough parsing input equivalent to:
                 *
                 *     deftype foo :: list<f64>;
                 **/

                std::vector<Token> tk_v{
                    Token::deftype_token(),
                    Token::symbol_token("foo"),
                    Token::doublecolon_token(),
                    Token::symbol_token("list"),
                    Token::leftangle_token(),
                    Token::symbol_token("f64"),
                    Token::rightangle_token(),
                    Token::semicolon_token(),
                };

                utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

                const auto & result = parser->result();
                {
                    // placeholder for form's sake.
                    // deftype doesn't actuallly produce any executable content

                    auto expr = obj<AExpression,DConstant>::from(result.result_expr());
                    REQUIRE(expr);
                }

                log && fixture->log_memory_layout(&log);
            }
        }

        TEST_CASE("SchematikaParser-batch-deftype2", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_batch_deftype2,
                        c_debug_flag_v);
        }

        namespace {
            void test_interactive_def2(ParserFixture * fixture)
            {
                scope log(XO_DEBUG_(fixture->debug_flag_));

                auto parser = fixture->parser_;

                parser->begin_interactive_session();

                {
                    /**  Walkthrough parsing input equivalent to:
                     *
                     *     def foo : f64 = 3.141593 ;
                     *
                     **/

                    std::vector<Token> tk_v{
                        Token::def_token(),
                        Token::symbol_token("foo"),
                        Token::colon_token(),
                        Token::symbol_token("f64"),
                        Token::singleassign_token(),
                        Token::f64_token("3.141593"),
                        Token::semicolon_token(),
                    };

                    utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

                    const auto & result = parser->result();
                    {
                        auto expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                        REQUIRE(expr);
                    }

                    parser->reset_result();
                }

                {
                    /** Walkthrough parsing input equivalent to:
                     *
                     *    foo ;
                     *
                     **/

                    std::vector<Token> tk_v{
//                    Token::f64_token("2.0"),
//                    Token::star_token(),
                        Token::symbol_token("foo"),
                        Token::semicolon_token(),
                    };

                    utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

                    const auto & result = parser->result();
                    {
                        auto expr = obj<AExpression,DVarRef>::from(result.result_expr());
                        REQUIRE(expr);
                    }
                }

                log && fixture->log_memory_layout(&log);
            }
        }

        TEST_CASE("SchematikaParser-interactive-def2", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_def2,
                        c_debug_flag_v);
        }

        void test_interactive_integer(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    1011 ;
             *
             **/

            {
                auto & result = parser->on_token(Token::i64_token("1011"));

                log && log("after integer token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == true);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_incomplete());
            }

            {
                auto & result = parser->on_token(Token::semicolon_token());

                log && log("after semicolon token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == false);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_expression());
                REQUIRE(result.result_expr());

                auto expr = obj<AExpression,DConstant>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->value());

                auto value_i64 = obj<AGCObject,DInteger>::from(expr->value());

                REQUIRE(value_i64);

                REQUIRE(value_i64->value() == 1011);
            }

            //REQUIRE(result.is_error());
            //// illegal input on token
            //REQUIRE(result.error_description());

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-integer", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_integer,
                        c_debug_flag_v);
        }

        void test_interactive_float(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    3.14159265 ;
             *
             **/

            {
                auto & result = parser->on_token(Token::f64_token("3.14159265"));

                log && log("after float token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == true);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_incomplete());
            }

            {
                auto & result = parser->on_token(Token::semicolon_token());

                log && log("after semicolon token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == false);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_expression());
                REQUIRE(result.result_expr());

                auto expr = obj<AExpression,DConstant>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->value());

                auto value_f64 = obj<AGCObject,DFloat>::from(expr->value());

                REQUIRE(value_f64);

                REQUIRE(value_f64->value() == 3.14159265);
            }

            //REQUIRE(result.is_error());
            //// illegal input on token
            //REQUIRE(result.error_description());

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-float", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_float,
                        c_debug_flag_v);
        }

        void test_interactive_string(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    "hello world" ;
             *
             **/

            {
                auto & result = parser->on_token(Token::string_token("hello world"));

                log && log("after string token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == true);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_incomplete());
            }

            {
                auto & result = parser->on_token(Token::semicolon_token());

                log && log("after semicolon token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == false);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_expression());
                REQUIRE(result.result_expr());

                auto expr = obj<AExpression,DConstant>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->value());

                auto value_str = obj<AGCObject,DString>::from(expr->value());

                REQUIRE(value_str);

                REQUIRE(strcmp(value_str->chars(), "hello world") == 0);
            }

            //REQUIRE(result.is_error());
            //// illegal input on token
            //REQUIRE(result.error_description());

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-string", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_string,
                        c_debug_flag_v);
        }

        void test_interactive_nil(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    nil ;
             *
             **/

            {
                auto & result = parser->on_token(Token::nil_token());

                log && log("after nil token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == true);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_incomplete());
            }

            {
                auto & result = parser->on_token(Token::semicolon_token());

                log && log("after semicolon token:");
                log && log(xtag("parser", &parser));
                log && log(xtag("result", result));

                REQUIRE(parser->has_incomplete_expr() == false);
                REQUIRE(!result.is_error());
                REQUIRE(result.is_expression());
                REQUIRE(result.result_expr());

                auto expr = obj<AExpression,DConstant>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->value());

                auto value_list = obj<AGCObject,DList>::from(expr->value());

                REQUIRE(value_list);

                REQUIRE(value_list->is_empty());
            }

            //REQUIRE(result.is_error());
            //// illegal input on token
            //REQUIRE(result.error_description());

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-nil", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_nil,
                        c_debug_flag_v);
        }

        void test_interactive_arith(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    3.14159265 * 0.5 ;
             *
             **/

            std::vector<Token> tk_v{
                Token::f64_token("3.14159265"),
                Token::star_token(),
                Token::f64_token("0.5"),
                Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_mul");

                auto lhs = obj<AExpression,DConstant>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_f64 = obj<AGCObject,DFloat>::from(lhs->value());
                REQUIRE(lhs_f64);
                REQUIRE(lhs_f64->value() == 3.14159265);

                auto rhs = obj<AExpression,DConstant>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_f64 = obj<AGCObject,DFloat>::from(rhs->value());
                REQUIRE(rhs_f64);
                REQUIRE(rhs_f64->value() == 0.5);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-arith", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_arith,
                        c_debug_flag_v);
        }

        void test_interactive_arith2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    3.14159265 / 10.0 ;
             *
             **/

            std::vector<Token> tk_v{
                Token::f64_token("3.14159265"),
                Token::slash_token(),
                Token::f64_token("10.0"),
                Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_div");

                auto lhs = obj<AExpression,DConstant>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_f64 = obj<AGCObject,DFloat>::from(lhs->value());
                REQUIRE(lhs_f64);
                REQUIRE(lhs_f64->value() == 3.14159265);

                auto rhs = obj<AExpression,DConstant>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_f64 = obj<AGCObject,DFloat>::from(rhs->value());
                REQUIRE(rhs_f64);
                REQUIRE(rhs_f64->value() == 10.0);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-arith2", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_arith2,
                        c_debug_flag_v);
        }

        void test_interactive_arith3(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    7 * 2 - 3;
             *
             **/

            std::vector<Token> tk_v{
                Token::i64_token("7"),
                Token::star_token(),
                Token::i64_token("2"),
                Token::minus_token(),
                Token::i64_token("3"),
                Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);
                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_sub");

                auto lhs = obj<AExpression,DApplyExpr>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_lhs = obj<AExpression,DConstant>::from(lhs->arg(0));
                REQUIRE(lhs_lhs);
                auto lhs_lhs_i64 = obj<AGCObject,DInteger>::from(lhs_lhs->value());
                REQUIRE(lhs_lhs_i64);
                REQUIRE(lhs_lhs_i64->value() == 7);

                auto lhs_rhs = obj<AExpression,DConstant>::from(lhs->arg(1));
                REQUIRE(lhs_rhs);
                auto lhs_rhs_i64 = obj<AGCObject,DInteger>::from(lhs_rhs->value());
                REQUIRE(lhs_rhs_i64);
                REQUIRE(lhs_rhs_i64->value() == 2);

                auto rhs = obj<AExpression,DConstant>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_i64 = obj<AGCObject,DInteger>::from(rhs->value());
                REQUIRE(rhs_i64);
                REQUIRE(rhs_i64->value() == 3);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-arith3", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_arith3,
                        c_debug_flag_v);
        }

        void test_interactive_arith4(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    7 + 2 / 3;
             *
             **/

            std::vector<Token> tk_v{
                Token::i64_token("7"),
                Token::plus_token(),
                Token::i64_token("2"),
                Token::slash_token(),
                Token::i64_token("3"),
                Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);
                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_add");

                auto lhs = obj<AExpression,DConstant>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_i64 = obj<AGCObject,DInteger>::from(lhs->value());
                REQUIRE(lhs_i64->value() == 7);

                auto rhs = obj<AExpression,DApplyExpr>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_lhs = obj<AExpression,DConstant>::from(rhs->arg(0));
                REQUIRE(rhs_lhs);
                auto rhs_lhs_i64 = obj<AGCObject,DInteger>::from(rhs_lhs->value());
                REQUIRE(rhs_lhs_i64);
                REQUIRE(rhs_lhs_i64->value() == 2);

                auto rhs_rhs = obj<AExpression,DConstant>::from(rhs->arg(1));
                REQUIRE(rhs_rhs);
                auto rhs_rhs_i64 = obj<AGCObject,DInteger>::from(rhs_rhs->value());
                REQUIRE(rhs_rhs_i64);
                REQUIRE(rhs_rhs_i64->value() == 3);
            }

            log && fixture->log_memory_layout(&log);
        } /*test_interactive_arith4*/

        TEST_CASE("SchematikaParser-interactive-arith4", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_arith4,
                        c_debug_flag_v);
        }

#ifdef OBSOLETE
        TEST_CASE("SchematikaParser-interactive-arith3-bad", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr bool c_debug_flag = true;
            scope log(XO_DEBUG_(c_debug_flag), xtag("test", testname));

            ParserFixture fixture(ArenaNameStr::concat(testname), false /*!gc*/, c_debug_flag);
            auto parser = fixture.parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    7 * 2 - 3 4;
             *
             **/

            std::vector<Token> tk_v{
                Token::i64_token("7"),
                Token::star_token(),
                Token::i64_token("2"),
                Token::minus_token(),
                Token::i64_token("3"),
                Token::i64_token("4"),
                Token::semicolon_token(),
            };

            INFO(testname);

            utest_tokenizer_loop(&parser, tk_v, c_debug_flag);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);
                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_sub");

                auto lhs = obj<AExpression,DApplyExpr>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_lhs = obj<AExpression,DConstant>::from(lhs->arg(0));
                REQUIRE(lhs_lhs);
                auto lhs_lhs_i64 = obj<AGCObject,DInteger>::from(lhs_lhs->value());
                REQUIRE(lhs_lhs_i64);
                REQUIRE(lhs_lhs_i64->value() == 7);

                auto lhs_rhs = obj<AExpression,DConstant>::from(lhs->arg(1));
                REQUIRE(lhs_rhs);
                auto lhs_rhs_i64 = obj<AGCObject,DInteger>::from(lhs_rhs->value());
                REQUIRE(lhs_rhs_i64);
                REQUIRE(lhs_rhs_i64->value() == 2);

                auto rhs = obj<AExpression,DConstant>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_i64 = obj<AGCObject,DInteger>::from(rhs->value());
                REQUIRE(rhs_i64);
                REQUIRE(rhs_i64->value() == 3);
            }

            log && fixture.log_memory_layout(&log);
        }
#endif // OBSOLETE

#ifdef NOPE
        void test_interactive_cmpne(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    312 != 312 ;
             *    ^   ^  ^   ^
             *    0   1  2   3
             **/

            std::vector<Token> tk_v{
                /* [0] */ Token::i64_token("312"),
                /* [1] */ Token::cmpne_token(),
                /* [2] */ Token::i64_token("312"),
                /* [3] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_cmpne");

                auto lhs = obj<AExpression,DConstant>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_i64 = obj<AGCObject,DInteger>::from(lhs->value());
                REQUIRE(lhs_i64);
                REQUIRE(lhs_i64->value() == 312);

                auto rhs = obj<AExpression,DConstant>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_i64 = obj<AGCObject,DInteger>::from(rhs->value());
                REQUIRE(rhs_i64);
                REQUIRE(rhs_i64->value() == 312);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-cmpne", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_cmpne,
                        c_debug_flag_v);
        }

        void test_interactive_cmpeq(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    312 == 312 ;
             *    ^   ^  ^   ^
             *    0   1  2   3
             **/

            std::vector<Token> tk_v{
                /* [0] */ Token::i64_token("312"),
                /* [1] */ Token::cmpeq_token(),
                /* [2] */ Token::i64_token("312"),
                /* [3] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DApplyExpr>::from(result.result_expr());
                REQUIRE(expr);

                REQUIRE(expr->n_args() == 2);

                auto fn = obj<AExpression,DConstant>::from(expr->fn());
                REQUIRE(fn);

                auto pm = obj<AGCObject,DPrimitive_gco_2_gco_gco>::from(fn->value());
                REQUIRE(pm);
                REQUIRE(pm->name() == "_cmpeq");

                auto lhs = obj<AExpression,DConstant>::from(expr->arg(0));
                REQUIRE(lhs);

                auto lhs_i64 = obj<AGCObject,DInteger>::from(lhs->value());
                REQUIRE(lhs_i64);
                REQUIRE(lhs_i64->value() == 312);

                auto rhs = obj<AExpression,DConstant>::from(expr->arg(1));
                REQUIRE(rhs);

                auto rhs_i64 = obj<AGCObject,DInteger>::from(rhs->value());
                REQUIRE(rhs_i64);
                REQUIRE(rhs_i64->value() == 312);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-cmpeq", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_cmpeq,
                        c_debug_flag_v);
        }

        void test_interactive_if1(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            {
                /** Walkthrough parsing input equivalent to:
                 *
                 *    def n = 4 ;
                 *    ^   ^ ^ ^ ^
                 *    0   1 2 3 4
                 **/

                std::vector<Token> tk_v{
                    /* [0] */ Token::def_token(),
                    /* [1] */ Token::symbol_token("n"),
                    /* [2] */ Token::singleassign_token(),
                    /* [3] */ Token::i64_token("4"),
                    /* [4] */ Token::semicolon_token()
                };

                utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);
            }

            {
                const auto & result = parser->result();

                auto expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(expr);
            }

            {
                parser->reset_result();

                /** Walkthrough parsing input equivalent to:
                 *
                 *    if (n == 4) then 1 else n * 5 ;
                 *    ^  ^^ ^  ^^ ^    ^ ^    ^ ^ ^ ^
                 *    0  1| 3  4| 6    7 8    9 a b c
                 *        2     5
                 **/

                std::vector<Token> tk_v{
                    /* [0] */ Token::if_token(),
                    /* [1] */   Token::leftparen_token(),
                    /* [2] */     Token::symbol_token("n"),
                    /* [3] */     Token::cmpeq_token(),
                    /* [4] */     Token::i64_token("4"),
                    /* [5] */   Token::rightparen_token(),
                    /* [6] */ Token::then_token(),
                    /* [7] */   Token::i64_token("1"),
                    /* [8] */ Token::else_token(),
                    /* [9] */   Token::symbol_token("n"),
                    /* [a] */   Token::star_token(),
                    /* [b] */   Token::i64_token("5"),
                    /* [c] */ Token::semicolon_token()
                };

                utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);
            }

            const auto & result = parser->result();
            {
                auto expr = obj<AExpression,DIfElseExpr>::from(result.result_expr());
                REQUIRE(expr);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-if1", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};

            test_driver(testname,
                        &test_interactive_if1,
                        c_debug_flag_v);
        }
#endif

        void test_interactive_lambda(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    lambda (n : i64, r : i64) -> i64 { 123 }
             *    ^      ^^ ^ ^  ^ ^ ^ ^  ^ ^  ^   ^ ^   ^
             *    0      1| 3 4  5 6 7 8  9 a  b   c d   e
             *            2
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::lambda_token(),
                /* [ 1] */   Token::leftparen_token(),
                /* [ 2] */     Token::symbol_token("n"),
                /* [ 3] */     Token::colon_token(),
                /* [ 4] */     Token::symbol_token("i64"),
                /* [ 5] */   Token::comma_token(),
                /* [ 6] */     Token::symbol_token("r"),
                /* [ 7] */     Token::colon_token(),
                /* [ 8] */     Token::symbol_token("i64"),
                /* [ 9] */   Token::rightparen_token(),
                /* [ a] */ Token::yields_token(),
                /* [ b] */ Token::symbol_token("i64"),
                /* [ c] */ Token::leftbrace_token(),
                /* [ d] */   Token::i64_token("123"),
                /* [ e] */ Token::rightbrace_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-lambda", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_interactive_lambda,
                        c_debug_flag_v);
        }

        void test_interactive_if2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    if true then 777 else "fooey" ;
             *    ^  ^    ^    ^   ^    ^       ^
             *    0  1    2    3   4    5       6
             **/

            std::vector<Token> tk_v{
                /* [0] */ Token::if_token(),
                /* [1] */   Token::bool_token("true"),
                /* [2] */ Token::then_token(),
                /* [3] */   Token::i64_token("777"),
                /* [4] */ Token::else_token(),
                /* [5] */   Token::string_token("fooey"),
                /* [6] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-if2", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_interactive_if2,
                        c_debug_flag_v);
        }

        void test_interactive_lambda2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    lambda (x : i64) -> i64 { x * x }
             *    ^      ^^ ^  ^  ^  ^ ^  ^ ^ ^ ^ ^
             *    0      1| 3  4  5  6 7  8 9 a b c
             *            2
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::lambda_token(),
                /* [ 1] */   Token::leftparen_token(),
                /* [ 2] */     Token::symbol_token("x"),
                /* [ 3] */     Token::colon_token(),
                /* [ 4] */     Token::symbol_token("i64"),
                /* [ 5] */   Token::rightparen_token(),
                /* [ 6] */ Token::yields_token(),
                /* [ 7] */ Token::symbol_token("i64"),
                /* [ 8] */ Token::leftbrace_token(),
                /* [ 9] */   Token::symbol_token("x"),
                /* [ a] */   Token::star_token(),
                /* [ b] */   Token::symbol_token("x"),
                /* [ c] */ Token::rightbrace_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-lambda2", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_interactive_lambda2,
                        c_debug_flag_v);
        }

        void test_interactive_apply(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    (lambda (x : i64) { x * x })(13) ;
             *    ^^      ^^ ^  ^ ^ ^ ^ ^ ^ ^^^^ ^ ^
             *    0|      2| 4  5 6 7 8 9 a b|d| f g
             *     1       3                 c e
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::leftparen_token(),

                /* [ 1] */   Token::lambda_token(),
                /* [ 2] */     Token::leftparen_token(),
                /* [ 3] */       Token::symbol_token("x"),
                /* [ 4] */       Token::colon_token(),
                /* [ 5] */       Token::symbol_token("i64"),
                /* [ 6] */     Token::rightparen_token(),
                /* [ 7] */     Token::leftbrace_token(),
                /* [ 8] */       Token::symbol_token("x"),
                /* [ 9] */       Token::star_token(),
                /* [ a] */       Token::symbol_token("x"),
                /* [ b] */     Token::rightbrace_token(),
                /* [ c] */   Token::rightparen_token(),
                /* [ d] */   Token::leftparen_token(),
                /* [ e] */     Token::i64_token("13"),
                /* [ f] */   Token::rightparen_token(),
                /* [ g] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-apply", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_interactive_apply,
                        c_debug_flag_v);
        }

        void test_interactive_apply2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    (lambda (x : i64, y : i64) { x * y })(13, 15) ;
             *    ^^      ^^ ^  ^  ^ ^^ ^  ^ ^ ^ ^ ^ ^^^^ ^ ^ ^ ^
             *    0|      2| 4  5  6 7| 9  a b c d e f|h| j k l m
             *     1       3          8               g i
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::leftparen_token(),

                /* [ 1] */   Token::lambda_token(),
                /* [ 2] */     Token::leftparen_token(),
                /* [ 3] */       Token::symbol_token("x"),
                /* [ 4] */       Token::colon_token(),
                /* [ 5] */       Token::symbol_token("i64"),
                /* [ 6] */     Token::comma_token(),
                /* [ 7] */       Token::symbol_token("y"),
                /* [ 8] */       Token::colon_token(),
                /* [ 9] */       Token::symbol_token("i64"),
                /* [ a] */     Token::rightparen_token(),

                /* [ b] */     Token::leftbrace_token(),
                /* [ c] */       Token::symbol_token("x"),
                /* [ d] */       Token::star_token(),
                /* [ e] */       Token::symbol_token("y"),
                /* [ f] */     Token::rightbrace_token(),

                /* [ g] */   Token::rightparen_token(),

                /* [ h] */   Token::leftparen_token(),
                /* [ i] */     Token::i64_token("13"),
                /* [ j] */     Token::comma_token(),
                /* [ k] */     Token::i64_token("15"),
                /* [ l] */   Token::rightparen_token(),

                /* [ m] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-interactive-apply2", "[reader2][SchematikaParser]")
        {
            // top-level apply, with multiple arguments

            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_interactive_apply2,
                        c_debug_flag_v);
        }

        void test_batch_def2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    def fact = lambda (n) { if (n == 0) then 1 else n * fact(n - 1) };
             *    ^   ^    ^ ^      ^^^ ^ ^  ^^ ^  ^^ ^    ^ ^    ^ ^ ^   ^^ ^ ^^ ^^
             *    0   1    2 3      4|6 7 8  9| b  c| e    f g    h i j   k| m n| p|
             *                       5        a     d                      l    o  q
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::def_token(),

                /* [ 1] */ Token::symbol_token("fact"),
                /* [ 2] */ Token::singleassign_token(),
                /* [ 3] */ Token::lambda_token(),
                /* [ 4] */   Token::leftparen_token(),
                /* [ 5] */       Token::symbol_token("n"),
                /* [ 6] */   Token::rightparen_token(),
                /* [ 7] */ Token::leftbrace_token(),
                /* [ 8] */   Token::if_token(),
                /* [ 9] */     Token::leftparen_token(),
                /* [ a] */       Token::symbol_token("n"),
                /* [ b] */       Token::cmpeq_token(),
                /* [ c] */       Token::i64_token("0"),
                /* [ d] */     Token::rightparen_token(),
                /* [ e] */   Token::then_token(),
                /* [ f] */     Token::i64_token("1"),
                /* [ g] */   Token::else_token(),
                /* [ h] */     Token::symbol_token("n"),
                /* [ i] */     Token::star_token(),
                /* [ j] */     Token::symbol_token("fact"),
                /* [ k] */     Token::leftparen_token(),
                /* [ l] */       Token::symbol_token("n"),
                /* [ m] */       Token::minus_token(),
                /* [ n] */       Token::i64_token("1"),
                /* [ o] */     Token::rightparen_token(),
                /* [ p] */     Token::rightbrace_token(),
                /* [ q] */     Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-def2", "[reader2][SchematikaParser]")
        {
            // top-level recursive function definition

            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_def2,
                        c_debug_flag_v);
        }

        void test_batch_qliteral1(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ 4.5 } ;
             *    ^ ^   ^ ^ ^
             *    0 1   2 3 4
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),

                /* [ 1] */ Token::leftbrace_token(),
                /* [ 2] */   Token::f64_token("4.5"),
                /* [ 3] */ Token::rightbrace_token(),
                /* [ 4] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qliteral1", "[reader2][SchematikaParser]")
        {
            // top-level recursive function definition

            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qliteral1,
                        c_debug_flag_v);

        }

        void test_batch_qliteral2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ 4.5 } + #q { 7.2 };
             *    ^ ^ ^   ^ ^ ^  ^ ^   ^^
             *    0 1 2   3 4 5  6 7   8|
             *                          9
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),
                /* [ 1] */ Token::leftbrace_token(),
                /* [ 2] */   Token::f64_token("4.5"),
                /* [ 3] */ Token::rightbrace_token(),

                /* [ 4] */ Token::plus_token(),

                /* [ 5] */ Token::quote_token(),
                /* [ 6] */ Token::leftbrace_token(),
                /* [ 7] */   Token::f64_token("7.2"),
                /* [ 8] */ Token::rightbrace_token(),

                /* [ 9] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qliteral2", "[reader2][SchematikaParser]")
        {
            // top-level recursive function definition

            const auto & testname = Catch::getResultCapture().getCurrentTestName();

                        // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qliteral2,
                        c_debug_flag_v);

        }

        void test_batch_qlist(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ (4.5 7.2) };
             *    ^ ^ ^^   ^  ^ ^^
             *    0 1 2|   4  5 6|
             *         3         7
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),
                /* [ 1] */ Token::leftbrace_token(),
                /* [ 2] */   Token::leftparen_token(),
                /* [ 3] */     Token::f64_token("4.5"),
                /* [ 4] */     Token::f64_token("7.2"),
                /* [ 5] */   Token::rightparen_token(),
                /* [ 6] */ Token::rightbrace_token(),
                /* [ 7] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qlist", "[reader2][SchematikaParser]")
        {
            // top-level recursive function definition

            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qlist,
                        c_debug_flag_v);
        }

        void test_batch_qlist2(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ (4 7.2) };
             *    ^ ^ ^^ ^  ^ ^^
             *    0 1 2| 4  5 6|
             *         3       7
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),
                /* [ 1] */ Token::leftbrace_token(),
                /* [ 2] */   Token::leftparen_token(),
                /* [ 3] */     Token::i64_token("4"),
                /* [ 4] */     Token::f64_token("7.2"),
                /* [ 5] */   Token::rightparen_token(),
                /* [ 6] */ Token::rightbrace_token(),
                /* [ 7] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qlist2", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qlist2,
                        c_debug_flag_v);
        }

        void test_batch_qarray(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ [4.5 7.2] };
             *    ^ ^ ^^   ^  ^ ^^
             *    0 1 2|   4  5 6|
             *         3         7
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),
                /* [ 1] */ Token::leftbrace_token(),
                /* [ 2] */   Token::leftbracket_token(),
                /* [ 3] */     Token::f64_token("4.5"),
                /* [ 4] */     Token::f64_token("7.2"),
                /* [ 5] */   Token::rightbracket_token(),
                /* [ 6] */ Token::rightbrace_token(),
                /* [ 7] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qarray", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qarray,
                        c_debug_flag_v);
        }

        void test_batch_qdict0(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ {} };
             *    ^ ^ ^^ ^^
             *    0 1 2| 4|
             *         3  5
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),
                /* [ 1] */ Token::leftbrace_token(),

                /* [ 2] */   Token::leftbrace_token(),
                /* [ 3] */   Token::rightbrace_token(),

                /* [ 4] */ Token::rightbrace_token(),
                /* [ 5] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qdict0", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qdict0,
                        c_debug_flag_v);
        }

        void test_batch_qdict1(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            /** Walkthrough parsing input equivalent to:
             *
             *    #q{ {name: "kobold"; alignment: "chaotic evil"; hp: 15} };
             *    ^ ^ ^^   ^ ^       ^ ^        ^ ^             ^ ^ ^ ^ ^ ^^
             *    0 1 2|   4 5       6 7        8 9             a b c d e f|
             *         3                                                   g
             **/

            std::vector<Token> tk_v{
                /* [ 0] */ Token::quote_token(),
                /* [ 1] */ Token::leftbrace_token(),

                /* [ 2] */   Token::leftbrace_token(),

                /* [ 3] */     Token::symbol_token("name"),
                /* [ 4] */     Token::colon_token(),
                /* [ 5] */     Token::string_token("kobold"),
                /* [ 6] */     Token::semicolon_token(),

                /* [ 7] */     Token::symbol_token("alignment"),
                /* [ 8] */     Token::colon_token(),
                /* [ 9] */     Token::string_token("chaotic evil"),
                /* [ a] */     Token::semicolon_token(),

                /* [ b] */     Token::symbol_token("hp"),
                /* [ c] */     Token::colon_token(),
                /* [ d] */     Token::i64_token("15"),

                /* [ e] */   Token::rightbrace_token(),
                /* [ f] */ Token::rightbrace_token(),
                /* [ g] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-qdict1", "[reader2][SchematikaParser]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            // [0] arena; [1] gc
            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_qdict1,
                        c_debug_flag_v);
        }

        /** feed @p tk_v, returning the index of the first token that
         *  produced a parse error, or tk_v.size() if none did.
         *
         *  utest_tokenizer_loop() cannot express this -- it REQUIREs success
         *  on every token -- and a negative case wants to assert WHERE it
         *  fails, not merely that it does.
         **/
        std::size_t
        utest_first_error_index(ParserFixture * fixture,
                                const std::vector<Token> & tk_v,
                                std::string * p_err_text)
        {
            for (std::size_t i = 0; i < tk_v.size(); ++i) {
                const auto & result = fixture->parser_->on_token(tk_v[i]);

                if (result.is_error()) {
                    if (p_err_text && result.error_description())
                        *p_err_text = tostr(result.error_description());

                    return i;
                }
            }

            return tk_v.size();
        } /*utest_first_error_index*/

        /** `def foo = prompt k { 1; };`
         *
         *  prompt in rhs position, which is DExpectExprSsm's -- the path
         *  .xo-backlog/delimited-continuations/issues/01 is about.  Reaching
         *  the DPromptExpr needs only DDefineExpr::rhs(), so this asserts the
         *  tree rather than merely that the parse survived.
         **/
        void
        test_batch_prompt_rhs(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::prompt_token(),
                /* [4] */ Token::symbol_token("k"),
                /* [5] */ Token::in(),
                /* [6] */ Token::leftbrace_token(),
                /* [7] */ Token::i64_token("1"),
                /* [8] */ Token::semicolon_token(),
                /* [9] */ Token::rightbrace_token(),
                /* [10] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);

                auto prompt_expr
                    = obj<AExpression,DPromptExpr>::from(def_expr->rhs());
                REQUIRE(prompt_expr);

                REQUIRE(prompt_expr->name());
                REQUIRE(std::string_view(*prompt_expr->name()) == std::string_view("k"));
                REQUIRE(prompt_expr->body());
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-prompt-rhs",
                  "[reader2][SchematikaParser][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_prompt_rhs,
                        c_debug_flag_v);
        }

        /** the ticket's acceptance input:
         *    def foo = lambda (x : i64) { prompt k { x + 1; } };
         *  prompt nested inside a lambda body
         **/
        void
        test_batch_prompt_in_lambda(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [ 0] */ Token::def_token(),
                /* [ 1] */ Token::symbol_token("foo"),
                /* [ 2] */ Token::singleassign_token(),
                /* [ 3] */ Token::lambda_token(),
                /* [ 4] */ Token::leftparen_token(),
                /* [ 5] */ Token::symbol_token("x"),
                /* [ 6] */ Token::colon_token(),
                /* [ 7] */ Token::symbol_token("i64"),
                /* [ 8] */ Token::rightparen_token(),
                /* [ 9] */ Token::leftbrace_token(),
                /* [10] */ Token::prompt_token(),
                /* [11] */ Token::symbol_token("k"),
                /* [12] */ Token::in(),
                /* [13] */ Token::leftbrace_token(),
                /* [14] */ Token::symbol_token("x"),
                /* [15] */ Token::plus_token(),
                /* [16] */ Token::i64_token("1"),
                /* [17] */ Token::semicolon_token(),
                /* [18] */ Token::rightbrace_token(),
                /* [19] */ Token::rightbrace_token(),
                /* [20] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-prompt-in-lambda",
                  "[reader2][SchematikaParser][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname,
                        &test_batch_prompt_in_lambda,
                        c_debug_flag_v);
        }

        /** negatives: a malformed prompt must produce a DIAGNOSTIC, not an
         *  abort.  xo-expression2/issues/02 is a null-field abort in this
         *  same family (a DTypename with a null type_), and DPromptExpr::make
         *  documents that both its name and body may be nullptr -- so the
         *  failure mode is worth pinning, not assumed.
         **/
        void
        test_batch_prompt_no_name(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            fixture->parser_->begin_interactive_session();

            /* def foo = prompt { 1; };   <- body where the name should be */
            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::prompt_token(),
                /* [4] */ Token::leftbrace_token(),
                /* [5] */ Token::i64_token("1"),
                /* [6] */ Token::semicolon_token(),
                /* [7] */ Token::rightbrace_token(),
                /* [8] */ Token::semicolon_token(),
            };

            std::string err_text;
            const std::size_t i_err
                = utest_first_error_index(fixture, tk_v, &err_text);

            INFO(tostr(xtag("i_err", i_err), xtag("err", err_text)));

            /* MEASURED, not predicted: the name slot rejects the brace, and
             * the diagnostic names the machine that did it
             */
            REQUIRE(i_err == 4);
            REQUIRE(err_text.find("DExpectSymbolSsm") != std::string::npos);
            REQUIRE(err_text.find("symbol") != std::string::npos);
        }

        TEST_CASE("SchematikaParser-batch-prompt-no-name",
                  "[reader2][SchematikaParser][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_prompt_no_name, c_debug_flag_v);
        }

        void
        test_batch_prompt_no_body(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            fixture->parser_->begin_interactive_session();

            /* def foo = prompt k;   <- semicolon where the body should be */
            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::prompt_token(),
                /* [4] */ Token::symbol_token("k"),
                /* [5] */ Token::semicolon_token(),
            };

            std::string err_text;
            const std::size_t i_err
                = utest_first_error_index(fixture, tk_v, &err_text);

            INFO(tostr(xtag("i_err", i_err), xtag("err", err_text)));

            /* MEASURED, not predicted.  Since issues/08 the prompt itself
             * rejects this: after the name it expects `on` or `in`, and a
             * semicolon is neither.  Before, the body slot had already been
             * opened and DExpectExprSsm did the rejecting
             */
            REQUIRE(i_err == 5);
            REQUIRE(err_text.find("DPromptSsm") != std::string::npos);
            REQUIRE(err_text.find("on|in") != std::string::npos);
        }

        TEST_CASE("SchematikaParser-batch-prompt-no-body",
                  "[reader2][SchematikaParser][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_prompt_no_body, c_debug_flag_v);
        }

        /** `def foo = capture k;`
         *
         *  capture in rhs position, which is DExpectExprSsm's.  A capture has NO
         *  body, so DCaptureSsm completes inside on_parsed_symbol() -- the
         *  semicolon that follows belongs to the enclosing define, not to the
         *  capture.  That is the one structural difference from prompt, and the
         *  thing this test is really pinning.
         *
         *  Note `capture k` with no enclosing prompt is accepted here: the
         *  prompt it names may be established by a caller, so the error is
         *  the evaluator's, not the parser's.
         **/
        void
        test_batch_capture_rhs(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::capture_token(),
                /* [4] */ Token::symbol_token("k"),
                /* [5] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);

                auto capture_expr
                    = obj<AExpression,DCaptureExpr>::from(def_expr->rhs());
                REQUIRE(capture_expr);

                REQUIRE(capture_expr->name());
                REQUIRE(std::string_view(*capture_expr->name()) == std::string_view("k"));
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-capture-rhs",
                  "[reader2][SchematikaParser][capture]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_capture_rhs, c_debug_flag_v);
        }

        /** `def foo = prompt k { capture k; };`
         *
         *  the shape the whole effort is for: a capture inside the body of the
         *  prompt that delimits it.  Asserts the nesting, which is what makes
         *  the two ssms composable rather than merely individually correct
         **/
        void
        test_batch_capture_in_prompt(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::prompt_token(),
                /* [4] */ Token::symbol_token("k"),
                /* [5] */ Token::in(),
                /* [6] */ Token::leftbrace_token(),
                /* [7] */ Token::capture_token(),
                /* [8] */ Token::symbol_token("k"),
                /* [9] */ Token::semicolon_token(),
                /* [10] */ Token::rightbrace_token(),
                /* [11] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);

                auto prompt_expr
                    = obj<AExpression,DPromptExpr>::from(def_expr->rhs());
                REQUIRE(prompt_expr);
                REQUIRE(std::string_view(*prompt_expr->name()) == std::string_view("k"));

                /* the body is a sequence; its single element is the capture */
                auto body_seq
                    = obj<AExpression,DSequenceExpr>::from(prompt_expr->body());
                REQUIRE(body_seq);
                REQUIRE(body_seq->size() == 1);

                auto capture_expr
                    = obj<AExpression,DCaptureExpr>::from((*body_seq.data())[0]);
                REQUIRE(capture_expr);
                REQUIRE(std::string_view(*capture_expr->name()) == std::string_view("k"));
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-capture-in-prompt",
                  "[reader2][SchematikaParser][capture][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_capture_in_prompt, c_debug_flag_v);
        }

        /** `def foo = prompt k on (v, kk) { v; } on return (x) { x; } in { 1; };`
         *
         *  Both handler clauses, asserting they land on the DPromptExpr in the
         *  right slots.  The clauses parse as lambdas -- DPromptSsm delegates
         *  to DLambdaSsm with the keyword elided -- so this also pins that the
         *  delegation produces DLambdaExpr and not something else.
         *
         *  `kk`, not `k`: the prompt's name and a formal are different things,
         *  and reusing the name here would hide a confusion between them.
         **/
        void
        test_batch_prompt_clauses(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [ 0] */ Token::def_token(),
                /* [ 1] */ Token::symbol_token("foo"),
                /* [ 2] */ Token::singleassign_token(),
                /* [ 3] */ Token::prompt_token(),
                /* [ 4] */ Token::symbol_token("k"),
                /* [ 5] */ Token::on_token(),
                /* [ 6] */ Token::leftparen_token(),
                /* [ 7] */ Token::symbol_token("v"),
                /* [ 8] */ Token::comma_token(),
                /* [ 9] */ Token::symbol_token("kk"),
                /* [10] */ Token::rightparen_token(),
                /* [11] */ Token::leftbrace_token(),
                /* [12] */ Token::symbol_token("v"),
                /* [13] */ Token::semicolon_token(),
                /* [14] */ Token::rightbrace_token(),
                /* [15] */ Token::on_token(),
                /* [16] */ Token::symbol_token("return"),
                /* [17] */ Token::leftparen_token(),
                /* [18] */ Token::symbol_token("x"),
                /* [19] */ Token::rightparen_token(),
                /* [20] */ Token::leftbrace_token(),
                /* [21] */ Token::symbol_token("x"),
                /* [22] */ Token::semicolon_token(),
                /* [23] */ Token::rightbrace_token(),
                /* [24] */ Token::in(),
                /* [25] */ Token::leftbrace_token(),
                /* [26] */ Token::i64_token("1"),
                /* [27] */ Token::semicolon_token(),
                /* [28] */ Token::rightbrace_token(),
                /* [29] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);

                auto prompt_expr
                    = obj<AExpression,DPromptExpr>::from(def_expr->rhs());
                REQUIRE(prompt_expr);
                REQUIRE(std::string_view(*prompt_expr->name()) == std::string_view("k"));
                REQUIRE(prompt_expr->body());

                /* both clauses present, and both are lambdas */
                REQUIRE(prompt_expr->on_expr());
                REQUIRE(obj<AExpression,DLambdaExpr>::from(prompt_expr->on_expr()));

                REQUIRE(prompt_expr->on_return_expr());
                REQUIRE(obj<AExpression,DLambdaExpr>::from(prompt_expr->on_return_expr()));
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-prompt-clauses",
                  "[reader2][SchematikaParser][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_prompt_clauses, c_debug_flag_v);
        }

        /** a prompt with NO clauses still has empty clause slots -- the
         *  `on`-less form must not acquire one by accident
         **/
        void
        test_batch_prompt_no_clauses(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::prompt_token(),
                /* [4] */ Token::symbol_token("k"),
                /* [5] */ Token::in(),
                /* [6] */ Token::leftbrace_token(),
                /* [7] */ Token::i64_token("1"),
                /* [8] */ Token::semicolon_token(),
                /* [9] */ Token::rightbrace_token(),
                /* [10] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);

                auto prompt_expr
                    = obj<AExpression,DPromptExpr>::from(def_expr->rhs());
                REQUIRE(prompt_expr);
                REQUIRE(prompt_expr->body());
                REQUIRE(!prompt_expr->on_expr());
                REQUIRE(!prompt_expr->on_return_expr());
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-prompt-no-clauses",
                  "[reader2][SchematikaParser][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_prompt_no_clauses, c_debug_flag_v);
        }

        /** `def foo = perform k 1;`
         *
         *  A perform has an OPERAND, so unlike a capture it is not an atom and
         *  does not route through DProgressSsm itself -- the value expression
         *  does that, and hands back the token that ended it.  DPerformSsm
         *  forwards that token, which is what lets the enclosing define see
         *  its own `;`.  That forwarding is what this test pins
         **/
        void
        test_batch_perform_rhs(ParserFixture * fixture)
        {
            scope log(XO_DEBUG_(fixture->debug_flag_));

            auto parser = fixture->parser_;

            parser->begin_interactive_session();

            std::vector<Token> tk_v{
                /* [0] */ Token::def_token(),
                /* [1] */ Token::symbol_token("foo"),
                /* [2] */ Token::singleassign_token(),
                /* [3] */ Token::perform_token(),
                /* [4] */ Token::symbol_token("k"),
                /* [5] */ Token::i64_token("1"),
                /* [6] */ Token::semicolon_token(),
            };

            utest_tokenizer_loop(fixture, tk_v, fixture->debug_flag_);

            const auto & result = parser->result();
            {
                auto def_expr = obj<AExpression,DDefineExpr>::from(result.result_expr());
                REQUIRE(def_expr);

                auto perform_expr
                    = obj<AExpression,DPerformExpr>::from(def_expr->rhs());
                REQUIRE(perform_expr);

                REQUIRE(perform_expr->name());
                REQUIRE(std::string_view(*perform_expr->name()) == std::string_view("k"));
                REQUIRE(perform_expr->value_expr());
            }

            log && fixture->log_memory_layout(&log);
        }

        TEST_CASE("SchematikaParser-batch-perform-rhs",
                  "[reader2][SchematikaParser][perform]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            constexpr std::array<bool, 2> c_debug_flag_v = {{false, false}};
            test_driver(testname, &test_batch_perform_rhs, c_debug_flag_v);
        }

    } /*namespace ut*/
} /*namespace xo*/

/* end SchematikaParser.test.cpp */
