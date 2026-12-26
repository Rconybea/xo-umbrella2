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
#include <xo/expression2/ShiftExpr.hpp>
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
    using xo::scm::DShiftExpr;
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
                                  "(prompt k { 1; });",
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
                                  "prompt k { 1; }",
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
                                  "(prompt a { (prompt b { 2; }); });",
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
         * No surface syntax reaches a continuation value until shift lands, so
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

        /* the empty continuation: prompt k { shift k }, where nothing follows
         * the shift inside the body.  k v re-instates the delimiter, resumes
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
                                              0 /*n_frame*/));

            REQUIRE(require_integer(apply_continuation(fixture, k,
                                                       DInteger::box<AGCObject>(mm, 7)))
                    == 7);

            /* a continuation is a value: invoking it does not consume it */
            REQUIRE(require_integer(apply_continuation(fixture, k,
                                                       DInteger::box<AGCObject>(mm, 9)))
                    == 9);
        }

        /* prompt k { shift k; 20; 30; }: the captured segment is the seq-cont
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
                                              1 /*n_frame*/));

            for (int i = 0; i < 2; ++i) {
                INFO(xtag("i_invocation", i));

                REQUIRE(require_integer(apply_continuation(fixture, k,
                                                           DInteger::box<AGCObject>(mm, 0)))
                        == 30);

                /* execution ran through a copy; the template is as captured */
                REQUIRE(template_frame->i_seq() == 0);
            }
        }
        /* .xo-backlog/delimited-continuations/issues/04: DShiftExpr exists as a
         * type so the parser and printers can be built against it; capture
         * does not exist yet.  Evaluating one THROWS rather than aborting, so
         * the diagnostic is catchable and this is assertable -- an abort next
         * to a throw is the worse of the two, see
         * .xo-backlog/xo-expression2/issues/02
         */
        TEST_CASE("VsmShiftExpr-eval-throws", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            VsmFixture fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);
            fixture.vsm_->begin_interactive_session();

            auto mm = fixture.vsm_->allocator();

            auto shift_expr
                = DShiftExpr::make(mm, fixture.vsm_->stringtable()->intern("k"));

            REQUIRE(shift_expr.data());

            /* the name reaches the diagnostic: a shift that cannot be
             * evaluated should still say WHICH prompt it wanted
             */
            REQUIRE_THROWS_WITH(fixture.vsm_->start_eval(shift_expr),
                                Catch::Contains("prompt_name")
                                && Catch::Contains("not implemented"));
        }
        /* end to end from TEXT: the tokenizer must recognise the keyword, the
         * parser must build a DShiftExpr inside the prompt body, and the vsm
         * must reach _do_eval_shift_op.  The hand-built cases above exercise
         * none of the first two -- they start from Token values or from an
         * expression tree
         */
        TEST_CASE("VsmShiftExpr-from-source-throws", "[interpreter2][VSM][delimited]")
        {
            const auto & testname = Catch::getResultCapture().getCurrentTestName();
            constexpr bool c_debug_flag = false;

            VsmFixture fixture(ArenaNameStr::from_cstr(testname.c_str()), c_debug_flag);
            fixture.vsm_->begin_interactive_session();

            REQUIRE_THROWS_WITH
                (fixture.vsm_->read_eval_print(span_type::from_cstr("prompt k { shift k; };\n"),
                                               false /*eof*/),
                 Catch::Contains("prompt_name") && Catch::Contains("not implemented"));
        }

    } /*namespace ut*/
} /*namespace xo*/

/* end SchematikaParser.test.cpp */
