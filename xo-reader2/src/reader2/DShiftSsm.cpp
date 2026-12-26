/** @file DShiftSsm.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "DExpectSymbolSsm.hpp"
#include "ProgressSsm.hpp"
#include "ParserStack.hpp"
#include "ShiftSsm.hpp"
#include "ParserStateMachine.hpp"
#include "syntaxstatetype.hpp"
#include <xo/expression2/ShiftExpr.hpp>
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
        shiftstatetype_descr(shiftstatetype x) {
            switch(x) {
            case shiftstatetype::invalid: return "invalid";
            case shiftstatetype::sh_0: return "sh_0";
            case shiftstatetype::sh_1: return "sh_1";
            case shiftstatetype::sh_2: return "sh_2";
            default: break;
            }

            return "???shiftstatetype";
        }

        DShiftSsm::DShiftSsm()
        {}

        obj<ASyntaxStateMachine,DShiftSsm>
        DShiftSsm::make(DArena & parser_mm)
        {
            return obj<ASyntaxStateMachine,DShiftSsm>(_make(parser_mm));
        }

        DShiftSsm *
        DShiftSsm::_make(DArena & parser_mm)
        {
            void * mem = parser_mm.alloc(typeseq::id<DShiftSsm>(),
                                         sizeof(DShiftSsm));

            return new (mem) DShiftSsm();
        }

        void
        DShiftSsm::start(ParserStateMachine * p_psm)
        {
            DArena::Checkpoint ckp = p_psm->parser_alloc().checkpoint();

            p_psm->push_ssm(ckp, DShiftSsm::make(p_psm->parser_alloc()));
            /* re-feed the keyword, so the fresh ssm advances sh_0 -> sh_1;
             * DPromptSsm::start() does the same with its own keyword
             */
            p_psm->on_token(Token::shift_token());
        }

        syntaxstatetype
        DShiftSsm::ssm_type() const noexcept
        {
            return syntaxstatetype::shiftexpr;
        }

        std::string_view
        DShiftSsm::get_expect_str() const noexcept
        {
            switch (this->shstate_) {
            case shiftstatetype::invalid:
            case shiftstatetype::n_shiftstatetype:
                assert(false); // impossible
                break;
            case shiftstatetype::sh_0:
                return "shift";
            case shiftstatetype::sh_1:
                return "symbol";
            case shiftstatetype::sh_2:
                return "semicolon";
            }

            return "???shiftstatetype";
        }

        void
        DShiftSsm::on_token(const Token & tk,
                            ParserStateMachine * p_psm)
        {
            if (tk.tk_type() == tokentype::tk_shift) {
                this->on_shift_token(tk, p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DShiftSsm::on_shift_token(const Token & tk,
                                  ParserStateMachine * p_psm)
        {
            (void)tk;

            if (shstate_ == shiftstatetype::sh_0) {
                this->shstate_ = shiftstatetype::sh_1;

                /* the name of the prompt to cut at */
                DExpectSymbolSsm::start(p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DShiftSsm::on_parsed_symbol(std::string_view sym,
                                    ParserStateMachine * p_psm)
        {
            if (shstate_ == shiftstatetype::sh_1) {
                this->shstate_ = shiftstatetype::sh_2;

                static_assert(!DUniqueString::is_gc_eligible());

                this->prompt_name_ = p_psm->intern_string(sym);

                /* no body: the name completes a shift, so this ssm finishes
                 * here rather than in on_parsed_expression()
                 */
                auto shift_expr = DShiftExpr::make(p_psm->expr_alloc(),
                                                   prompt_name_);

                p_psm->pop_ssm(); // this shift

                /* a shift is an ATOM -- like a literal or a varref, and
                 * unlike a prompt, which ends at its closing brace.  What may
                 * follow is an infix operator or a terminator, and
                 * DProgressSsm is what resolves that:
                 *
                 *   shift k;
                 *   shift k + 1;
                 *
                 * so this routes exactly as DExpectExprSsm::on_i64_token
                 * does.  Delivering the expression upward instead leaves the
                 * following semicolon with nowhere to go -- MEASURED: that
                 * was an error at the ';' of `prompt k { shift k; }`
                 */
                if (p_psm->stack()->parent()) {
                    auto parent_ssm = (obj<ASyntaxStateMachine,DProgressSsm>::from
                                       (p_psm->stack()->parent()->top()));

                    if (parent_ssm) {
                        /* an enclosing DProgressSsm wants the atom itself */
                        p_psm->pop_ssm();
                        p_psm->on_parsed_expression(shift_expr);
                        return;
                    }
                }

                DProgressSsm::start(p_psm->parser_alloc(),
                                    shift_expr,
                                    p_psm);
                return;
            }

            Super::on_parsed_symbol(sym, p_psm);
        }

        void
        DShiftSsm::pretty(xo::pp::PpSink & sink) const
        {
            /* named local: get_expect_str() returns BY VALUE */
            const auto expect = this->get_expect_str();

            sink.pretty_struct("DShiftSsm",
                               field("shstate", shstate_),
                               field("expect", expect));
        }

        void
        DShiftSsm::visit_gco_children(VisitReason reason,
                                      obj<AGCObjectVisitor> gc) noexcept
        {
            /* prompt_name_ is a DUniqueString: not gc-eligible, see the
             * static_assert in on_parsed_symbol().  Nothing else to visit --
             * a shift has no body
             */
            (void)reason;
            (void)gc;
        }
    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_VIA_CONVERSION(xo::scm::shiftstatetype, xo::scm::shiftstatetype_descr);
    }
} /*namespace xo*/

/* end DShiftSsm.cpp */
