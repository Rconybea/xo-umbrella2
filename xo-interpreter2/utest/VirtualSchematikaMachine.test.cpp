/** @file VirtualSchematikaMachine.test.cpp
 *
 *  @author Roland Conybeare, Jan 2026
 **/

#include <xo/interpreter2/Closure.hpp>
#include <xo/interpreter2/DelimitedContinuation.hpp>
#include <xo/interpreter2/VirtualSchematikaMachine.hpp>
#include <xo/interpreter2/VsmSeqContFrame.hpp>
#include <xo/interpreter2/init_interpreter2.hpp>
#include <xo/expression2/ApplyExpr.hpp>
#include <xo/expression2/Constant.hpp>
#include <xo/expression2/SequenceExpr.hpp>
#include <xo/expression2/CaptureExpr.hpp>
#include <xo/object2/Array.hpp>
#include <xo/object2/Boolean.hpp>
#include <xo/object2/Float.hpp>
#include <xo/object2/Integer.hpp>
#include <xo/object2/List.hpp>
#include <xo/object2/RuntimeError.hpp>
#include <xo/stringtable2/UniqueString.hpp>
#include <xo/alloc2/Arena.hpp>
#include <xo/alloc2/abox.hpp>
#include <xo/facet/TypeRegistry.hpp>
#include <xo/ppsink/scope.hpp>
#include <xo/ppsink/scope_macros.hpp>
#include <catch2/catch.hpp>

namespace xo {
    using xo::pp::scope;
    using xo::pp::xtag;
    using xo::scm::DVirtualSchematikaMachine;
    using xo::scm::VsmConfig;
    using xo::scm::VsmResultExt;
    using xo::scm::DClosure;
    using xo::scm::AExpression;
    using xo::scm::DApplyExpr;
    using xo::scm::DConstant;
    using xo::scm::DDelimitedContinuation;
    using xo::scm::DSequenceExpr;
    using xo::scm::DCaptureExpr;
    using xo::scm::DVsmSeqContFrame;
    using xo::scm::TypeRef;
    using xo::scm::VsmInstr;
    using xo::scm::VsmResult;
    using xo::scm::DString;
    using xo::scm::DUniqueString;  // aks Symbol in lisp
    using xo::scm::DList;
    using xo::scm::DArray;
    using xo::scm::DFloat;
    using xo::scm::DBoolean;
    using xo::scm::DInteger;
//    using xo::scm::DRuntimeError;
    using xo::mm::AGCObject;
    using xo::mm::MemorySizeInfo;
    using xo::mm::AAllocator;
    using xo::mm::DArena;
    using xo::mm::ArenaConfig;
    using xo::facet::FacetRegistry;
    using xo::facet::TypeRegistry;
    using xo::reflect::typeseq;
    using span_type = xo::scm::DVirtualSchematikaMachine::span_type;
    using xo::flatstring;
    using Catch::Matchers::WithinAbs;

    using std::cout;
    using std::endl;

    static InitEvidence s_init = (InitSubsys<S_interpreter2_tag>::require());

    namespace ut {
        struct ArenaShim {
            explicit ArenaShim(std::string_view name, std::size_t size = 16*1024)
            : arena_(ArenaConfig().with_name(ArenaNameStr::concat(name)).with_size(size))
            {
            }

            obj<AAllocator,DArena> to_op() { return obj<AAllocator,DArena>(&arena_); }

            DArena arena_;
        };

        struct VsmFixture {
            explicit VsmFixture(std::string_view testname,
                                bool debug_flag,
                                const VsmConfig & cfg = VsmConfig())
            : aux_mm_{testname}
            {
                vsm_.adopt(DVirtualSchematikaMachine::make(aux_mm_.to_op(),
                                                           cfg.with_debug_flag(debug_flag),
                                                           aux_mm_.to_op()));
            }

            ~VsmFixture() {}

            bool log_memory_layout(scope * p_log)
            {
                auto visitor = [p_log](const MemorySizeInfo & info) {
                    *p_log && (*p_log)(xtag("resource", info.resource_name_),
                                       xtag("used", info.used_),
                                       xtag("alloc", info.allocated_),
                                       xtag("commit", info.committed_),
                                       xtag("resv", info.reserved_));
                };

                aux_mm_.arena_.visit_pools(visitor);
                TypeRegistry::instance().visit_pools(visitor);
                FacetRegistry::instance().visit_pools(visitor);
                vsm_->visit_pools(visitor);

                return true;
            }

            /** @p must_exhaust expression must exhaust input.
             *                  otherwise mut *not* exhaust input
             **/
            span_type read_eval_verify(bool debug_flag,
                                       span_type input_span,
                                       std::function<bool (const VsmResultExt & x)> verify_result,
                                       bool must_exhaust,
                                       bool eof_flag)
            {
                scope log(XO_DEBUG_(debug_flag));

                // WARNING: res.value() is unstable - gc may move it

                VsmResultExt res = vsm_->read_eval_print(input_span, eof_flag);

                REQUIRE(res.is_value());
                REQUIRE(res.value());

                log && log(xtag("res.tseq", res.value()->_typeseq()),
                           xtag("res.type", TypeRegistry::id2name(res.value()->_typeseq())));

                REQUIRE(verify_result(res));

                if (must_exhaust) {
                    REQUIRE(res.remaining_.size() == 1);
                    REQUIRE(*res.remaining_.lo() == '\n');
                } else {
                    REQUIRE(res.remaining_.size() > 1);
                }

                return res.remaining_;
            }

            ArenaShim aux_mm_;
            abox<AGCObject,DVirtualSchematikaMachine> vsm_;
        };

        void vsm_std_utest_pattern(bool debug_flag,
                                   std::string_view testname,
                                   const char * input,
                                   std::function<bool (const VsmResultExt & x)> verify_fn,
                                   const VsmConfig & cfg = VsmConfig())
        {
            scope log(XO_DEBUG_(debug_flag), xtag("test", testname), xtag("input", input));
            bool eof_flag = false;
            bool must_exhaust = true;

            INFO(xtag("input", input));

            VsmFixture vsm_fixture(testname, debug_flag, cfg);

            vsm_fixture.vsm_->begin_interactive_session();

            vsm_fixture.read_eval_verify(debug_flag,
                                         span_type::from_cstr(input), verify_fn,
                                         must_exhaust, eof_flag);

            log && vsm_fixture.log_memory_layout(&log);
        }

        /** input comprises N expressions, with verify_fns.size() = N.
         **/
        void vsm_multi_utest_pattern(bool debug_flag,
                                     const ArenaNameStr & testname,
                                     const char * input,
                                     std::vector<std::function<bool (const VsmResultExt &)>> verify_fns,
                                     bool eof_flag = false,
                                     const VsmConfig & cfg = VsmConfig())
        {
            scope log(XO_DEBUG_(debug_flag), xtag("test", testname));

            VsmFixture vsm_fixture(testname, debug_flag, cfg);
            auto & vsm = vsm_fixture.vsm_;

            vsm_fixture.vsm_->begin_interactive_session();

            span_type remaining = span_type::from_cstr(input);

            for (std::size_t i = 0; i < verify_fns.size(); ++i) {
                log && log(xtag("i_expr", i), xtag("input", remaining));

                bool must_exhaust = (i + 1 == verify_fns.size());

                remaining
                    = vsm_fixture.read_eval_verify(debug_flag,
                                                   remaining,
                                                   verify_fns[i],
                                                   must_exhaust, eof_flag);
            }

            log && vsm_fixture.log_memory_layout(&log);
        }

        TEST_CASE("VirtualSchematikaMachine-ctor", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            bool c_debug_flag = true;
            scope log(XO_DEBUG_(c_debug_flag), xtag("test", testname));

            VsmFixture vsm_fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);

            log && vsm_fixture.log_memory_layout(&log);
        }

        TEST_CASE("VirtualSchematikaMachine-const1", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DFloat>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x._typeseq() == typeseq::id<DFloat>());
                REQUIRE_THAT(x.data()->value(), WithinAbs(3.141592635, 1e-6));

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag, ArenaNameStr::from_cstr(testname.c_str()), "3.1415926535;", verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-const2", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x._typeseq() == typeseq::id<DInteger>());
                REQUIRE(x.data()->value() == 1011);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag, ArenaNameStr::from_cstr(testname.c_str()), "1011;", verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-arith1", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DFloat>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x._typeseq() == typeseq::id<DFloat>());
                REQUIRE(x.data()->value() == 1.570796325);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "3.14159265 * 0.5;",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-arith2", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DFloat>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 6.2831853);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "3.14159265 / 0.5;", verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-cmp1", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DBoolean>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == true);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "123 == 123;",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-if", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DString>::from(*res.value());

                REQUIRE(x);
                REQUIRE(strcmp(x.data()->chars(), "equal") == 0);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "if 123 == 123 then \"equal\" else \"notequal\";",
                                  verify_fn);
        }

        /* WIP .xo-backlog/delimited-continuations/issues/02 step 1 */
        TEST_CASE("VirtualSchematikaMachine-prompt1", "[interpreter2][VSM][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = true;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 1);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "(prompt k in { 1; });",
                                  verify_fn);
        }

        /* nested prompts: inner must restore the OUTER prompt, not clear it */
        /* STATEMENT position, unparenthesised -- what a user actually types.
         * Needs DToplevelSeqSsm::on_prompt_token wired; the interactive
         * toplevel admits expressions, batch does not (see exprseqtype)
         */
        TEST_CASE("VirtualSchematikaMachine-prompt-toplevel", "[interpreter2][VSM][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 1);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "prompt k in { 1; }",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-prompt-nested", "[interpreter2][VSM][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 2);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "(prompt a in { (prompt b in { 2; }); });",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-lambda1", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DClosure>::from(*res.value());

                REQUIRE(x);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "lambda (x : i64) -> i64 { x * x; }",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-apply2", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x->value() == 195);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "(lambda (x : i64, y : i64) { x * y; })(13, 15);",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-def1", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DUniqueString>::from(*res.value());

                REQUIRE(x);
                REQUIRE(strcmp(x->chars(), "foo") == 0);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "def foo = 3.14159;",
                                  verify_fn);
        }

        TEST_CASE("VirtualSchematikaMachine-def2", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = true;

            vsm_multi_utest_pattern(c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                                    "def foo = 3.14159; foo;",
                {
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "foo") == 0);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DFloat>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE_THAT(x->value(), WithinAbs(3.14159, 1e-6));
                        return true;
                    }
                });
        }

        TEST_CASE("VirtualSchematikaMachine-def3", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = true;

            vsm_multi_utest_pattern(c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                "def fact = lambda (n) { if (n == 0) then 1 else n * fact(n - 1) };",
                {
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "fact") == 0);
                        return true;
                    }
                },
                /*eof_flag=*/true);
        }

        TEST_CASE("VirtualSchematikaMachine-if2", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = true;

            vsm_multi_utest_pattern(
                                    c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                "def n = 4; if (n == 4) then n * 3 else n * 5;",
                {
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "n") == 0);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DInteger>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(x->value() == 12);
                        return true;
                    }
                },
                /*eof_flag=*/true);
        }

        TEST_CASE("VirtualSchematikaMachine-fact0", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            vsm_multi_utest_pattern(
                                    c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                "def fact = lambda (n) { if (n == 0) then 1 else n * fact(n - 1) }; fact(4);",
                {
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "fact") == 0);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DInteger>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(x->value() == 24);
                        return true;
                    }
                },
                /*eof_flag=*/true);
        }

        TEST_CASE("VirtualSchematikaMachine-qliteral1", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = true;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DFloat>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x->value() == 4.5);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "#q{ 4.5 };",
                                  verify_fn,
                                  VsmConfig().with_parser_debug_flag(c_debug_flag));
        }

        TEST_CASE("VirtualSchematikaMachine-qlist", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DList>::from(*res.value());
                REQUIRE(x);
                REQUIRE(x->size() == 2);

                auto x0 = obj<AGCObject,DFloat>::from(x->at(0));
                REQUIRE(x0);
                REQUIRE(x0->value() == 4.5);

                auto x1 = obj<AGCObject,DFloat>::from(x->at(1));
                REQUIRE(x1);
                REQUIRE(x1->value() == 7.2);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "#q{ (4.5 7.2) };",
                                  verify_fn,
                                  VsmConfig().with_parser_debug_flag(c_debug_flag));
        }

        TEST_CASE("VirtualSchematikaMachine-qarray", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = true;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DArray>::from(*res.value());
                REQUIRE(x);
                REQUIRE(x->size() == 2);

                auto x0 = obj<AGCObject,DFloat>::from(x->at(0));
                REQUIRE(x0);
                REQUIRE(x0->value() == 4.5);

                auto x1 = obj<AGCObject,DFloat>::from(x->at(1));
                REQUIRE(x1);
                REQUIRE(x1->value() == 7.2);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  testname,
                                  "#q{ [4.5 7.2] };",
                                  verify_fn,
                                  VsmConfig().with_parser_debug_flag(c_debug_flag));
        }

        TEST_CASE("VirtualSchematikaMachine-report_memory_use", "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DBoolean>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x->value() == true);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "report-memory-use();",
                                  verify_fn,
                                  VsmConfig().with_parser_debug_flag(c_debug_flag));
        }
        /* .xo-backlog/delimited-continuations/issues/03 step 4.
         *
         * No surface syntax reaches a continuation value until capture lands, so
         * these build DDelimitedContinuation by hand and apply it through the
         * ordinary apply path
         */
        namespace {
            /** the vsm's value after applying @p k to @p arg **/
            obj<AGCObject> apply_continuation(VsmFixture & fixture,
                                              obj<AGCObject> k,
                                              obj<AGCObject> arg)
            {
                auto mm = fixture.vsm_->allocator();

                DApplyExpr * apply
                    = DApplyExpr::scaffold(mm,
                                           TypeRef(),
                                           obj<AExpression>(DConstant::make(mm, k)),
                                           1 /*n_args*/);

                apply->assign_arg(0, obj<AExpression>(DConstant::make(mm, arg)));

                const VsmResult & res
                    = fixture.vsm_->start_eval(obj<AExpression>
                                               (obj<AExpression,DApplyExpr>(apply)));

                REQUIRE(res.is_value());

                return res.value_ref();
            }

            /** @p x as a long, insisting that it is an integer **/
            long require_integer(obj<AGCObject> x) {
                auto n = obj<AGCObject,DInteger>::from(x);

                REQUIRE(n);

                return n->value();
            }
        } /*namespace*/

        /* the empty continuation: prompt k { capture k }, where nothing follows
         * the capture inside the body.  k v re-instates the delimiter, resumes
         * with nothing to run, and so returns v to k's own caller -- which is
         * what makes k behave as a function rather than as a jump
         */
        TEST_CASE("VsmDelimitedContinuation-empty", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            VsmFixture fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);
            fixture.vsm_->begin_interactive_session();

            auto mm = fixture.vsm_->allocator();

            auto k = obj<AGCObject,DDelimitedContinuation>
                (DDelimitedContinuation::make(mm,
                                              fixture.vsm_->stringtable()->intern("k"),
                                              obj<AGCObject>() /*template_stack*/,
                                              nullptr /*template_prompt_stack*/,
                                              VsmInstr::c_prompt_cont /*resume_pc*/,
                                              VsmInstr::c_sentinel /*resume_cont*/,
                                              0 /*n_frame*/,
                                              nullptr /*on_closure: composable*/,
                                              nullptr /*on_return_closure*/));

            REQUIRE(require_integer(apply_continuation(fixture, k,
                                                       DInteger::box<AGCObject>(mm, 7)))
                    == 7);

            /* a continuation is a value: invoking it does not consume it */
            REQUIRE(require_integer(apply_continuation(fixture, k,
                                                       DInteger::box<AGCObject>(mm, 9)))
                    == 9);
        }

        /* prompt k { capture k; 20; 30; }: the captured segment is the seq-cont
         * frame for the rest of the body, so k v evaluates 20 then 30 and
         * yields 30 for any v.
         *
         * _do_seq_cont_op mutates i_seq_ as it walks the sequence, which is
         * what makes this the test for copy-not-share: a second invocation
         * through a shared template would resume from a used-up index
         */
        TEST_CASE("VsmDelimitedContinuation-copies-template", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            VsmFixture fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);
            fixture.vsm_->begin_interactive_session();

            auto mm = fixture.vsm_->allocator();

            DSequenceExpr * seq = DSequenceExpr::_make_empty(mm);
            for (long i = 1; i <= 3; ++i) {
                seq->push_back(mm,
                               obj<AExpression>(DConstant::make(mm,
                                                                DInteger::box<AGCObject>(mm, 10*i))));
            }

            auto template_frame
                = DVsmSeqContFrame::make(mm,
                                         obj<AGCObject>() /*parent: supplied by the splice*/,
                                         VsmInstr::c_prompt_cont /*cont*/,
                                         seq,
                                         0 /*i_seq*/);

            auto k = obj<AGCObject,DDelimitedContinuation>
                (DDelimitedContinuation::make(mm,
                                              fixture.vsm_->stringtable()->intern("k"),
                                              template_frame,
                                              nullptr /*template_prompt_stack*/,
                                              VsmInstr::c_seq_cont /*resume_pc*/,
                                              VsmInstr::c_sentinel /*resume_cont*/,
                                              1 /*n_frame*/,
                                              nullptr /*on_closure: composable*/,
                                              nullptr /*on_return_closure*/));

            for (int i = 0; i < 2; ++i) {
                INFO(xtag("i_invocation", i));

                REQUIRE(require_integer(apply_continuation(fixture, k,
                                                           DInteger::box<AGCObject>(mm, 0)))
                        == 30);

                /* execution ran through a copy; the template is as captured */
                REQUIRE(template_frame->i_seq() == 0);
            }
        }
        /* a capture with no enclosing prompt is a USER error, not an
         * interpreter defect: the prompt it names could have been established
         * by a caller, so the parser accepts it (issues/05) and the evaluator
         * rejects it.  A DRuntimeError in value_, not a throw
         */
        TEST_CASE("VsmCaptureExpr-no-enclosing-prompt", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            VsmFixture fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);
            fixture.vsm_->begin_interactive_session();

            auto mm = fixture.vsm_->allocator();

            auto capture_expr
                = DCaptureExpr::make(mm, fixture.vsm_->stringtable()->intern("k"));

            REQUIRE(capture_expr.data());

            const VsmResult & res = fixture.vsm_->start_eval(capture_expr);

            REQUIRE(res.is_error());
        }
        /* end to end from TEXT: the tokenizer must recognise the keyword, the
         * parser must build a DCaptureExpr inside the prompt body, and the vsm
         * must capture.  The hand-built cases above exercise none of the first
         * two -- they start from Token values or from an expression tree.
         *
         * `capture k` RETURNS the continuation and control carries on, so the
         * body's value -- and hence the prompt's -- is the continuation itself
         */
        TEST_CASE("VsmCaptureExpr-captures-from-source", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto k = obj<AGCObject,DDelimitedContinuation>::from(*res.value());

                REQUIRE(k);
                REQUIRE(k->prompt_name());
                REQUIRE(std::string_view(*k->prompt_name()) == std::string_view("k"));

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "prompt k in { capture k; }",
                                  verify_fn);
        }

        /* capture it, keep it, invoke it -- twice.
         *
         * `prompt k { capture k; }` yields the continuation, so binding it makes
         * k reachable after the prompt has returned.  Invoking it resumes the
         * captured segment, which here is just "finish the body and return
         * through the delimiter", so `kk v` is v.
         *
         * The SECOND invocation is the point: it proves the capture-time copy
         * and the invocation-time copy are both doing their jobs.  Ordinary
         * control already ran through the original frames on the way out of
         * the prompt -- the seq frame's i_seq was advanced to completion --
         * so without the capture-time copy the template would be spent before
         * the first invocation, and without the per-invocation copy it would
         * be spent after it
         */
        TEST_CASE("VsmCaptureExpr-capture-then-invoke-twice", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            vsm_multi_utest_pattern(c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                "def kk = prompt k in { capture k; }; kk(5); kk(7);",
                {
                    [](const VsmResultExt & res) {
                        /* a define evaluates to the symbol it bound */
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "kk") == 0);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DInteger>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(x->value() == 5);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DInteger>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(x->value() == 7);
                        return true;
                    }
                });
        }

        /* k is the continuation of the prompt BODY, not of the prompt itself.
         *
         * The exit frame pushed by _do_call_delim_cont_op restores the
         * invoker's registers, but is deliberately NOT placed on
         * prompt_stack_.  So a `capture p` reached INSIDE a resumption
         * resolves against the invoker's prompts -- here, none -- rather than
         * against a prompt the invocation conjured up for itself.
         *
         * That is the composable (control-flavoured) k.  Re-installing the
         * prompt instead would give the shift-flavoured k, which is strictly
         * less primitive: `prompt p { k v }` recovers it, while nothing
         * recovers composability from a baked-in re-install.
         *
         * This is the ONLY test that can see the difference -- every other
         * resumption here is empty of captures -- so it is what pins the
         * decision (RC, 2026-12-25)
         */
        TEST_CASE("VsmDelimitedContinuation-does-not-reinstate-prompt",
                  "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            VsmFixture fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);
            fixture.vsm_->begin_interactive_session();

            auto mm = fixture.vsm_->allocator();
            const DUniqueString * p_name = fixture.vsm_->stringtable()->intern("p");

            /* body remainder: { 10; capture p; } resumed at element 0, so the
             * resumption goes on to evaluate `capture p`
             */
            DSequenceExpr * seq = DSequenceExpr::_make_empty(mm);
            seq->push_back(mm,
                           obj<AExpression>(DConstant::make(mm,
                                                            DInteger::box<AGCObject>(mm, 10))));
            seq->push_back(mm, obj<AExpression>(DCaptureExpr::make(mm, p_name)));

            auto template_frame
                = DVsmSeqContFrame::make(mm,
                                         obj<AGCObject>() /*parent: supplied by the splice*/,
                                         VsmInstr::c_prompt_cont /*cont*/,
                                         seq,
                                         0 /*i_seq*/);

            auto k = obj<AGCObject,DDelimitedContinuation>
                (DDelimitedContinuation::make(mm,
                                              p_name,
                                              template_frame,
                                              nullptr /*template_prompt_stack*/,
                                              VsmInstr::c_seq_cont /*resume_pc*/,
                                              VsmInstr::c_sentinel /*resume_cont*/,
                                              1 /*n_frame*/,
                                              nullptr /*on_closure: composable*/,
                                              nullptr /*on_return_closure*/));

            /* invoked with no prompt p anywhere in the invoker's context */
            auto apply = DApplyExpr::scaffold(mm,
                                              TypeRef(),
                                              obj<AExpression>(DConstant::make(mm, k)),
                                              1 /*n_args*/);
            apply->assign_arg(0,
                              obj<AExpression>(DConstant::make(mm,
                                                               DInteger::box<AGCObject>(mm, 0))));

            const VsmResult & res
                = fixture.vsm_->start_eval(obj<AExpression>
                                           (obj<AExpression,DApplyExpr>(apply)));

            /* the capture in the resumption finds no prompt p.  Were the
             * delimiter re-instated, it would find THAT and yield a
             * continuation instead
             */
            REQUIRE(res.is_error());
        }

        /* .xo-backlog/delimited-continuations/issues/08.
         *
         * `on return (x) ..` runs when the body completes NORMALLY, and its
         * result becomes the prompt's value.  That is what lets the normal
         * path and the effect path produce the same shape of answer -- see the
         * nondeterminism example in the ticket.
         *
         * It hooks into _do_prompt_cont_op, which is the one existing opcode
         * this ticket changes rather than extends, so the companion guard is
         * VirtualSchematikaMachine-prompt-toplevel: a prompt with NO clause
         * must still yield its body's value unchanged
         */
        TEST_CASE("VirtualSchematikaMachine-prompt-on-return", "[interpreter2][VSM][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 2);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "prompt h on return (x) { x + 1; } in { 1; }",
                                  verify_fn);
        }

        /* an `on` clause with nothing performing to it is inert: the prompt
         * still evaluates to its body's value.  Until perform lands
         * (issues/09) this is the only thing that can be asserted about it,
         * and it is worth asserting -- a stored closure that perturbed normal
         * evaluation would otherwise go unnoticed
         */
        TEST_CASE("VirtualSchematikaMachine-prompt-on-clause-inert", "[interpreter2][VSM][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 7);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "prompt h on (v, k) { v; } in { 7; }",
                                  verify_fn);
        }

        /* both clauses, in order.  The `on` clause stays inert; the return
         * clause still applies -- i.e. parsing two clauses does not disturb
         * which one is which
         */
        TEST_CASE("VirtualSchematikaMachine-prompt-both-clauses", "[interpreter2][VSM][prompt]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                auto x = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(x);
                REQUIRE(x.data()->value() == 30);

                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "prompt h on (v, k) { v; } on return (x) { x * 3; } in { 10; }",
                                  verify_fn);
        }

        /* a lambda with two or more UNANNOTATED formals.
         *
         * This did not parse at all before 2026-12-25:
         * DExpectFormalArgSsm::on_token handled tk_colon (a type annotation
         * follows) and tk_rightparen (an unannotated formal, last in the
         * list) but had no tk_comma arm, so `lambda (a, b)` fell through to
         * the error path.  Annotated formals were unaffected, because that
         * path exits through on_parsed_typedescr and leaves the comma for the
         * arglist ssm.
         *
         * Surfaced by issues/08, whose `on (v, k)` clause needs exactly this
         * shape and cannot annotate k's type.  Kept here rather than only in
         * reader2 because it is worth knowing the whole pipeline agrees
         */
        TEST_CASE("VirtualSchematikaMachine-lambda-two-unannotated-formals",
                  "[interpreter2][VSM]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            vsm_multi_utest_pattern(c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                                    "def add = lambda (a, b) { a + b; }; add(3, 4);",
                {
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "add") == 0);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DInteger>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(x->value() == 7);
                        return true;
                    }
                });
        }

        /* .xo-backlog/delimited-continuations/issues/09 -- an effect
         * operation, HANDLED.
         *
         * `perform h v` evaluates v, abandons the delimited context out to
         * prompt h, and applies h's `on (v, k)` clause to the value and the
         * abandoned segment.  The handler's result becomes the value of the
         * whole prompt expression.
         *
         * Each case below isolates one property, because `perform` is the
         * first construct where several could fail together and look alike
         */
        namespace {
            /** evaluate @p input, requiring a result (not an error) **/
            long perform_result(std::string_view testname, const char * input) {
                VsmFixture fixture(ArenaNameStr::concat(testname), false);
                fixture.vsm_->begin_interactive_session();

                auto res = fixture.vsm_->read_eval_print(span_type::from_cstr(input),
                                                         false /*eof*/);
                INFO(input);
                REQUIRE(res.is_value());
                REQUIRE(res.value());

                auto n = obj<AGCObject,DInteger>::from(*res.value());

                REQUIRE(n);

                return n->value();
            }

            /** true iff evaluating @p input yields a runtime error **/
            bool perform_is_error(std::string_view testname, const char * input) {
                VsmFixture fixture(ArenaNameStr::concat(testname), false);
                fixture.vsm_->begin_interactive_session();

                auto res = fixture.vsm_->read_eval_print(span_type::from_cstr(input),
                                                         false /*eof*/);
                INFO(input);

                return res.is_error();
            }
        } /*namespace*/

        /* the handler resumes once, which is the reader/state shape */
        TEST_CASE("VsmPerform-resume-once", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { k(41); } in { 1 + perform h 0; }")
                    == 42);
        }

        /* the handler DROPS k, so the `1 +` context is discarded.  This is the
         * property that distinguishes perform from capture, and the reason an
         * effect can be handled at all: without the abort the performer would
         * carry on and no handler could take over
         */
        TEST_CASE("VsmPerform-abandons-context", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { 5; } in { 1 + perform h 0; }")
                    == 5);
        }

        /* the performed value reaches the handler as v */
        TEST_CASE("VsmPerform-passes-value", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { v; } in { perform h 99; }")
                    == 99);
        }

        /* the handler resumes TWICE: (1+1) + (1+2).  This is nondeterminism's
         * shape, and the first thing from source to use the multi-shot
         * machinery issues/03 built.
         *
         * It also caught a real defect: DVsmApplyFrame::shallow_copy_with_parent
         * shared its args DArray with the original, so the second resumption
         * pushed into an array already at capacity, push_back failed silently,
         * and this gave 4.  The accumulator is now copied per frame copy
         */
        TEST_CASE("VsmPerform-resume-twice", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { k(1) + k(2); } in { 1 + perform h 0; }")
                    == 5);
        }

        /* no prompt of that name anywhere: a runtime error, since a caller
         * could have established one and the parser cannot know (issues/05)
         */
        TEST_CASE("VsmPerform-no-enclosing-prompt", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_is_error(testname, "perform nosuch 1;"));
        }

        /* the prompt exists but carries no `on` clause.  RC's call
         * (2026-12-25): a runtime error, rather than skipping such prompts
         * during the name search so an outer handler catches the operation
         */
        TEST_CASE("VsmPerform-prompt-without-on-clause", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_is_error(testname, "prompt h in { perform h 1; }"));
        }

        /* .xo-backlog/xo-reader2/issues/04 -- a brace block with more than one
         * statement.  Every body in the tree was single-statement before this,
         * so DSequenceSsm had only ever been asked for sequences of length
         * one, and two separate gaps were masking each other
         */
        TEST_CASE("VsmBlock-two-statements", "[interpreter2][VSM][block]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname, "prompt a in { 1; 2; }") == 2);
        }

        /* three, not just two: a loop that stops one element early still
         * passes the two-element case
         */
        TEST_CASE("VsmBlock-three-statements", "[interpreter2][VSM][block]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname, "prompt a in { 1; 2; 3; }") == 3);
        }

        /* a lambda body reaches the same sequence machinery through a
         * different parent ssm
         */
        TEST_CASE("VsmBlock-in-lambda-body", "[interpreter2][VSM][block]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            vsm_multi_utest_pattern(c_debug_flag,
                                    ArenaNameStr::from_cstr(testname.c_str()),
                                    "def f = lambda (n) { 1; n; }; f(5);",
                {
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DUniqueString>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(strcmp(x->chars(), "f") == 0);
                        return true;
                    },
                    [](const VsmResultExt & res) {
                        auto x = obj<AGCObject,DInteger>::from(*res.value());
                        REQUIRE(x);
                        REQUIRE(x->value() == 5);
                        return true;
                    }
                });
        }

        /* an EMPTY block is nil.
         *
         * `{ }` could not parse before issues/04, which is why
         * _do_eval_sequence_op's zero-length branch had never run -- and it
         * installed an empty VsmResult, which aborts read_eval_print's
         * assert(evalresult.is_value()).  nil keeps "every expression has a
         * value", rather than making absence viral through every consumer
         */
        TEST_CASE("VsmBlock-empty-is-nil", "[interpreter2][VSM][block]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            auto verify_fn = [](const VsmResultExt & res) {
                REQUIRE(obj<AGCObject,DList>::from(*res.value()));
                return true;
            };

            vsm_std_utest_pattern(c_debug_flag,
                                  ArenaNameStr::from_cstr(testname.c_str()),
                                  "prompt a in { }",
                                  verify_fn);
        }

        /* a doubled semicolon stays an ERROR: an empty statement is not an
         * expression, and `{ }` being legal does not make `{ 1; ; }` legal.
         * Pinned because the cancel path could plausibly have swallowed it
         */
        TEST_CASE("VsmBlock-doubled-semicolon-rejected", "[interpreter2][VSM][block]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_is_error(testname, "prompt a in { 1; ; }"));
        }

        /* a multi-statement body containing a perform: the two fixes compose */
        TEST_CASE("VsmBlock-with-perform", "[interpreter2][VSM][block][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { v; } in { 1; perform h 0; }")
                    == 0);
        }

        /* .xo-backlog/delimited-continuations/issues/10 -- DEEP handlers.
         *
         * A handler resumption RE-INSTALLS its prompt, so an effect performed
         * from inside the resumption reaches the same handler.  Without it
         * only the first operation of any computation could be handled, which
         * is what made every multi-operation handler -- state, a generator,
         * nondeterminism -- unwritable.
         *
         * The mechanism is that `perform` stores the delimiter's clauses on
         * the resumption while `capture` stores null, so "carries a handler"
         * IS the deep/shallow distinction and no flag is needed
         */
        TEST_CASE("VsmDeep-second-perform-reaches-handler", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            /* the first resumption contains the second perform.  Before
             * issues/10 this was "no enclosing prompt for perform" -- MEASURED
             */
            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { k(1); } in"
                                   " { perform h 0; perform h 0; }")
                    == 1);
        }

        /* the handler BODY is outside its own handler: a perform there goes to
         * an OUTER handler, and with none in scope it is an error.  Standard
         * deep-handler semantics, and the one case that must NOT change --
         * re-installing around the handler body instead of around the
         * resumption would be a different (and wrong) operator
         */
        TEST_CASE("VsmDeep-handler-body-is-outside", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_is_error(testname,
                                     "prompt h on (v, k) { perform h 0; } in"
                                     " { perform h 0; }"));
        }

        /* `on return` applies when a RESUMPTION completes, because a deep
         * resumption is a continuation of the handled computation.  This is
         * what makes a state handler's (value, store) pair possible
         */
        TEST_CASE("VsmDeep-on-return-applies-to-resumption", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { k(1); }"
                                   " on return (x) { x * 10; } in { perform h 0; }")
                    == 10);
        }

        /* and normal completion is unchanged by any of it */
        TEST_CASE("VsmDeep-normal-return-unchanged", "[interpreter2][VSM][effect]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();

            REQUIRE(perform_result(testname,
                                   "prompt h on (v, k) { 0; }"
                                   " on return (x) { x * 10; } in { 7; }")
                    == 70);
        }

    } /*namespace ut*/
} /*namespace xo*/

/* end SchematikaParser.test.cpp */
