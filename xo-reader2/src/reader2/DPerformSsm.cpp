/** @file DPerformSsm.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "DExpectExprSsm.hpp"
#include "DExpectSymbolSsm.hpp"
#include "PerformSsm.hpp"
#include "ParserStateMachine.hpp"
#include "syntaxstatetype.hpp"
#include <xo/expression2/PerformExpr.hpp>
#include <xo/alloc2/GCObject.hpp>
#include <xo/printable2/Printable.hpp>
#include <xo/facet/FacetRegistry.hpp>
#include <xo/arena/DArena.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::print::APrintable;
    using xo::mm::AGCObject;
    using xo::facet::FacetRegistry;
    using xo::reflect::typeseq;

    namespace scm {
        const char *
        performstatetype_descr(performstatetype x) {
            switch(x) {
            case performstatetype::invalid: return "invalid";
            case performstatetype::pf_0: return "pf_0";
            case performstatetype::pf_1: return "pf_1";
            case performstatetype::pf_2: return "pf_2";
            case performstatetype::pf_3: return "pf_3";
            default: break;
            }

            return "???performstatetype";
        }

        DPerformSsm::DPerformSsm()
        {}

        obj<ASyntaxStateMachine,DPerformSsm>
        DPerformSsm::make(DArena & parser_mm)
        {
            return obj<ASyntaxStateMachine,DPerformSsm>(_make(parser_mm));
        }

        DPerformSsm *
        DPerformSsm::_make(DArena & parser_mm)
        {
            void * mem = parser_mm.alloc(typeseq::id<DPerformSsm>(),
                                         sizeof(DPerformSsm));

            return new (mem) DPerformSsm();
        }

        void
        DPerformSsm::start(ParserStateMachine * p_psm)
        {
            DArena::Checkpoint ckp = p_psm->parser_alloc().checkpoint();

            p_psm->push_ssm(ckp, DPerformSsm::make(p_psm->parser_alloc()));
            /* re-feed the keyword, so the fresh ssm advances pf_0 -> pf_1;
             * DPromptSsm::start() does the same with its own keyword
             */
            p_psm->on_token(Token::perform_token());
        }

        syntaxstatetype
        DPerformSsm::ssm_type() const noexcept
        {
            return syntaxstatetype::performexpr;
        }

        std::string_view
        DPerformSsm::get_expect_str() const noexcept
        {
            switch (this->pfstate_) {
            case performstatetype::invalid:
            case performstatetype::n_performstatetype:
                assert(false); // impossible
                break;
            case performstatetype::pf_0:
                return "perform";
            case performstatetype::pf_1:
                return "symbol";
            case performstatetype::pf_2:
                return "expression";
            case performstatetype::pf_3:
                return "semicolon";
            }

            return "???performstatetype";
        }

        void
        DPerformSsm::on_token(const Token & tk,
                            ParserStateMachine * p_psm)
        {
            if (tk.tk_type() == tokentype::tk_perform) {
                this->on_perform_token(tk, p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DPerformSsm::on_perform_token(const Token & tk,
                                  ParserStateMachine * p_psm)
        {
            (void)tk;

            if (pfstate_ == performstatetype::pf_0) {
                this->pfstate_ = performstatetype::pf_1;

                /* the name of the prompt to cut at */
                DExpectSymbolSsm::start(p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DPerformSsm::on_parsed_symbol(std::string_view sym,
                                    ParserStateMachine * p_psm)
        {
            if (pfstate_ == performstatetype::pf_1) {
                this->pfstate_ = performstatetype::pf_2;

                static_assert(!DUniqueString::is_gc_eligible());

                this->prompt_name_ = p_psm->intern_string(sym);

                /* the value handed to the handler.  Unlike a capture, a
                 * perform is NOT an atom -- it has an operand -- so it does
                 * not route through DProgressSsm itself; the value expression
                 * does that internally and hands back the token that ended it
                 */
                DExpectExprSsm::start(p_psm);
                return;
            }

            Super::on_parsed_symbol(sym, p_psm);
        }

        void
        DPerformSsm::on_parsed_expression_with_token(obj<AExpression> expr,
                                                     const Token & tk,
                                                     ParserStateMachine * p_psm)
        {
            if (pfstate_ == performstatetype::pf_2) {
                this->pfstate_ = performstatetype::pf_3;
                this->value_expr_ = expr;

                auto perform_expr = DPerformExpr::make(p_psm->expr_alloc(),
                                                       prompt_name_,
                                                       value_expr_);

                p_psm->pop_ssm(); // this perform

                /* forward the terminating token: the `;` that ended the value
                 * expression belongs to whatever encloses this perform -- the
                 * define, the sequence, the toplevel
                 */
                p_psm->on_parsed_expression_with_token(perform_expr, tk);
                return;
            }

            Super::on_parsed_expression_with_token(expr, tk, p_psm);
        }

        void
        DPerformSsm::pretty(xo::pp::PpSink & sink) const
        {
            /* named local: get_expect_str() returns BY VALUE */
            const auto expect = this->get_expect_str();

            sink.pretty_struct("DPerformSsm",
                               field("pfstate", pfstate_),
                               field("expect", expect));
        }

        void
        DPerformSsm::visit_gco_children(VisitReason reason,
                                      obj<AGCObjectVisitor> gc) noexcept
        {
            /* prompt_name_ is a DUniqueString: not gc-eligible, see the
             * static_assert in on_parsed_symbol().  Nothing else to visit --
             * a perform has no body
             */
            gc.visit_poly_child(reason, &value_expr_);
        }
    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_VIA_CONVERSION(xo::scm::performstatetype, xo::scm::performstatetype_descr);
    }
} /*namespace xo*/

/* end DPerformSsm.cpp */
