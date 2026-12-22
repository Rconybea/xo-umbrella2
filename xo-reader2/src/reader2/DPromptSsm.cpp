/** @file DPromptSsm.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "DExpectExprSsm.hpp"
#include "DExpectSymbolSsm.hpp"
#include "PromptSsm.hpp"
#include "ParserStateMachine.hpp"
#include "syntaxstatetype.hpp"
#include <xo/expression2/PromptExpr.hpp>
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
        promptstatetype_descr(promptstatetype x) {
            switch(x) {
            case promptstatetype::invalid: return "invalid";
            case promptstatetype::pr_0: return "pr_0";
            case promptstatetype::pr_1: return "pr_1";
            case promptstatetype::pr_2: return "pr_2";
            case promptstatetype::pr_3: return "pr_3";
            default: break;
            }

            return "???promptstatetype";
        }

        DPromptSsm::DPromptSsm()
        {}

        obj<ASyntaxStateMachine,DPromptSsm>
        DPromptSsm::make(DArena & parser_mm)
        {
            return obj<ASyntaxStateMachine,DPromptSsm>(_make(parser_mm));
        }

        DPromptSsm *
        DPromptSsm::_make(DArena & parser_mm)
        {
            void * mem = parser_mm.alloc(typeseq::id<DPromptSsm>(),
                                         sizeof(DPromptSsm));

            return new (mem) DPromptSsm();
        }

        void
        DPromptSsm::start(ParserStateMachine * p_psm)
        {
            DArena::Checkpoint ckp = p_psm->parser_alloc().checkpoint();

            p_psm->push_ssm(ckp, DPromptSsm::make(p_psm->parser_alloc()));
            /* re-feed the keyword, so the fresh ssm advances pr_0 -> pr_1;
             * DLambdaSsm::start() does the same with its own keyword
             */
            p_psm->on_token(Token::prompt_token());
        }

        syntaxstatetype
        DPromptSsm::ssm_type() const noexcept
        {
            return syntaxstatetype::promptexpr;
        }

        std::string_view
        DPromptSsm::get_expect_str() const noexcept
        {
            switch (this->prstate_) {
            case promptstatetype::invalid:
            case promptstatetype::n_promptstatetype:
                assert(false); // impossible
                break;
            case promptstatetype::pr_0:
                return "prompt";
            case promptstatetype::pr_1:
                return "symbol";
            case promptstatetype::pr_2:
                return "expression";
            case promptstatetype::pr_3:
                return "semicolon";
            }

            return "???promptstatetype";
        }

        void
        DPromptSsm::on_token(const Token & tk,
                             ParserStateMachine * p_psm)
        {
            if (tk.tk_type() == tokentype::tk_prompt) {
                this->on_prompt_token(tk, p_psm);
                return;
            }

            /* everything else -- including the body's leftbrace, which
             * DExpectExprSsm consumes -- is not ours
             */
            Super::on_token(tk, p_psm);
        }

        void
        DPromptSsm::on_prompt_token(const Token & tk,
                                    ParserStateMachine * p_psm)
        {
            (void)tk;

            if (prstate_ == promptstatetype::pr_0) {
                this->prstate_ = promptstatetype::pr_1;

                /* the prompt name */
                DExpectSymbolSsm::start(p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DPromptSsm::on_parsed_symbol(std::string_view sym,
                                     ParserStateMachine * p_psm)
        {
            if (prstate_ == promptstatetype::pr_1) {
                this->prstate_ = promptstatetype::pr_2;

                static_assert(!DUniqueString::is_gc_eligible());

                this->prompt_name_ = p_psm->intern_string(sym);

                /* the body: DExpectExprSsm takes the leftbrace itself */
                DExpectExprSsm::start(p_psm);
                return;
            }

            Super::on_parsed_symbol(sym, p_psm);
        }

        void
        DPromptSsm::on_parsed_expression(obj<AExpression> expr,
                                         ParserStateMachine * p_psm)
        {
            if (prstate_ == promptstatetype::pr_2) {
                this->prstate_ = promptstatetype::pr_3;
                this->body_ = expr;

                auto prompt_expr = DPromptExpr::make(p_psm->expr_alloc(),
                                                     prompt_name_,
                                                     body_);

                p_psm->pop_ssm(); // this prompt
                p_psm->on_parsed_expression(prompt_expr);
                return;
            }

            Super::on_parsed_expression(expr, p_psm);
        }

        void
        DPromptSsm::pretty(xo::pp::PpSink & sink) const
        {
            obj<APrintable> body
                = FacetRegistry::instance().try_variant<APrintable,
                                                        AExpression>(body_);

            /* named local: get_expect_str() returns BY VALUE */
            const auto expect = this->get_expect_str();

            /* body_ is assigned only immediately before this ssm pops, so it
             * is null at every token boundary and absent from any rendering
             * of a live parser stack -- same as DLambdaSsm
             */
            sink.pretty_struct("DPromptSsm",
                               field("prstate", prstate_),
                               field("expect", expect),
                               field("body", body, bool(body)));
        }

        void
        DPromptSsm::visit_gco_children(VisitReason reason,
                                       obj<AGCObjectVisitor> gc) noexcept
        {
            /* prompt_name_ is a DUniqueString: not gc-eligible, see the
             * static_assert in on_parsed_symbol()
             */
            gc.visit_poly_child(reason, &body_);
        }
    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_VIA_CONVERSION(xo::scm::promptstatetype, xo::scm::promptstatetype_descr);
    }
} /*namespace xo*/

/* end DPromptSsm.cpp */
