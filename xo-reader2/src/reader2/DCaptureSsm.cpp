/** @file DCaptureSsm.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "DExpectSymbolSsm.hpp"
#include "ProgressSsm.hpp"
#include "ParserStack.hpp"
#include "CaptureSsm.hpp"
#include "ParserStateMachine.hpp"
#include "syntaxstatetype.hpp"
#include <xo/expression2/CaptureExpr.hpp>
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
        capturestatetype_descr(capturestatetype x) {
            switch(x) {
            case capturestatetype::invalid: return "invalid";
            case capturestatetype::ca_0: return "ca_0";
            case capturestatetype::ca_1: return "ca_1";
            case capturestatetype::ca_2: return "ca_2";
            default: break;
            }

            return "???capturestatetype";
        }

        DCaptureSsm::DCaptureSsm()
        {}

        obj<ASyntaxStateMachine,DCaptureSsm>
        DCaptureSsm::make(DArena & parser_mm)
        {
            return obj<ASyntaxStateMachine,DCaptureSsm>(_make(parser_mm));
        }

        DCaptureSsm *
        DCaptureSsm::_make(DArena & parser_mm)
        {
            void * mem = parser_mm.alloc(typeseq::id<DCaptureSsm>(),
                                         sizeof(DCaptureSsm));

            return new (mem) DCaptureSsm();
        }

        void
        DCaptureSsm::start(ParserStateMachine * p_psm)
        {
            DArena::Checkpoint ckp = p_psm->parser_alloc().checkpoint();

            p_psm->push_ssm(ckp, DCaptureSsm::make(p_psm->parser_alloc()));
            /* re-feed the keyword, so the fresh ssm advances ca_0 -> ca_1;
             * DPromptSsm::start() does the same with its own keyword
             */
            p_psm->on_token(Token::capture_token());
        }

        syntaxstatetype
        DCaptureSsm::ssm_type() const noexcept
        {
            return syntaxstatetype::captureexpr;
        }

        std::string_view
        DCaptureSsm::get_expect_str() const noexcept
        {
            switch (this->castate_) {
            case capturestatetype::invalid:
            case capturestatetype::n_capturestatetype:
                assert(false); // impossible
                break;
            case capturestatetype::ca_0:
                return "capture";
            case capturestatetype::ca_1:
                return "symbol";
            case capturestatetype::ca_2:
                return "semicolon";
            }

            return "???capturestatetype";
        }

        void
        DCaptureSsm::on_token(const Token & tk,
                            ParserStateMachine * p_psm)
        {
            if (tk.tk_type() == tokentype::tk_capture) {
                this->on_capture_token(tk, p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DCaptureSsm::on_capture_token(const Token & tk,
                                  ParserStateMachine * p_psm)
        {
            (void)tk;

            if (castate_ == capturestatetype::ca_0) {
                this->castate_ = capturestatetype::ca_1;

                /* the name of the prompt to cut at */
                DExpectSymbolSsm::start(p_psm);
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DCaptureSsm::on_parsed_symbol(std::string_view sym,
                                    ParserStateMachine * p_psm)
        {
            if (castate_ == capturestatetype::ca_1) {
                this->castate_ = capturestatetype::ca_2;

                static_assert(!DUniqueString::is_gc_eligible());

                this->prompt_name_ = p_psm->intern_string(sym);

                /* no body: the name completes a capture, so this ssm finishes
                 * here rather than in on_parsed_expression()
                 */
                auto capture_expr = DCaptureExpr::make(p_psm->expr_alloc(),
                                                   prompt_name_);

                p_psm->pop_ssm(); // this capture

                /* a capture is an ATOM -- like a literal or a varref, and
                 * unlike a prompt, which ends at its closing brace.  What may
                 * follow is an infix operator or a terminator, and
                 * DProgressSsm is what resolves that:
                 *
                 *   capture k;
                 *   capture k + 1;
                 *
                 * so this routes exactly as DExpectExprSsm::on_i64_token
                 * does.  Delivering the expression upward instead leaves the
                 * following semicolon with nowhere to go -- MEASURED: that
                 * was an error at the ';' of `prompt k { capture k; }`
                 */
                if (p_psm->stack()->parent()) {
                    auto parent_ssm = (obj<ASyntaxStateMachine,DProgressSsm>::from
                                       (p_psm->stack()->parent()->top()));

                    if (parent_ssm) {
                        /* an enclosing DProgressSsm wants the atom itself */
                        p_psm->pop_ssm();
                        p_psm->on_parsed_expression(capture_expr);
                        return;
                    }
                }

                DProgressSsm::start(p_psm->parser_alloc(),
                                    capture_expr,
                                    p_psm);
                return;
            }

            Super::on_parsed_symbol(sym, p_psm);
        }

        void
        DCaptureSsm::pretty(xo::pp::PpSink & sink) const
        {
            /* named local: get_expect_str() returns BY VALUE */
            const auto expect = this->get_expect_str();

            sink.pretty_struct("DCaptureSsm",
                               field("castate", castate_),
                               field("expect", expect));
        }

        void
        DCaptureSsm::visit_gco_children(VisitReason reason,
                                      obj<AGCObjectVisitor> gc) noexcept
        {
            /* prompt_name_ is a DUniqueString: not gc-eligible, see the
             * static_assert in on_parsed_symbol().  Nothing else to visit --
             * a capture has no body
             */
            (void)reason;
            (void)gc;
        }
    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_VIA_CONVERSION(xo::scm::capturestatetype, xo::scm::capturestatetype_descr);
    }
} /*namespace xo*/

/* end DCaptureSsm.cpp */
