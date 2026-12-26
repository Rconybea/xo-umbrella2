/** @file DExpectFormalArgSsm.cpp
 *
 *  @author Roland Conybeare, Jan 2026
 **/

#include "ExpectFormalArgSsm.hpp"
#include "ExpectSymbolSsm.hpp"
#include "ExpectTypeSsm.hpp"
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::scm::DVariable;
    using xo::reflect::TypeDescr;
    using xo::facet::typeseq;

    namespace scm {
        const char *
        formalstatetype_descr(formalstatetype x) {
            switch (x) {
            case formalstatetype::invalid:
            case formalstatetype::n_formalstatetype:
                return "?formalstatetype";
            case formalstatetype::formal_0:
                return "formal_0";
            case formalstatetype::formal_1:
                return "formal_1";
            case formalstatetype::formal_2:
                return "formal_2";
            }

            return "???formalstatetype";
        }

        DExpectFormalArgSsm::DExpectFormalArgSsm() = default;

        obj<ASyntaxStateMachine,DExpectFormalArgSsm>
        DExpectFormalArgSsm::make(DArena & mm)
        {
            return obj<ASyntaxStateMachine,DExpectFormalArgSsm>(_make(mm));
        }

        DExpectFormalArgSsm *
        DExpectFormalArgSsm::_make(DArena & mm)
        {
            void * mem = mm.alloc(typeseq::id<DExpectFormalArgSsm>(), sizeof(DExpectFormalArgSsm));

            return new (mem) DExpectFormalArgSsm();
        }

        void
        DExpectFormalArgSsm::start(ParserStateMachine * p_psm)
        {
            DArena::Checkpoint ckp = p_psm->parser_alloc().checkpoint();

            p_psm->push_ssm(ckp, DExpectFormalArgSsm::make(p_psm->parser_alloc()));

            DExpectSymbolSsm::start(p_psm);
        }

        syntaxstatetype
        DExpectFormalArgSsm::ssm_type() const noexcept {
            return syntaxstatetype::expect_formal_arg;
        }

        std::string_view
        DExpectFormalArgSsm::get_expect_str() const noexcept
        {
            switch(fstate_) {
            case formalstatetype::invalid:
            case formalstatetype::n_formalstatetype:
                break;
            case formalstatetype::formal_0:
                return "formal-name";
            case formalstatetype::formal_1:
                return "colon|typename";
            case formalstatetype::formal_2:
                return "typename";
            }

            return "?expect";
        }

        /** update state on incoming token @p tk,
         *  with overall parser state in @p p_psm
         **/
        void
        DExpectFormalArgSsm::on_token(const Token & tk,
                                      ParserStateMachine * p_psm)
        {
            switch (tk.tk_type()) {
            case tokentype::tk_colon:
                this->on_colon_token(tk, p_psm);
                return;
            case tokentype::tk_rightparen:
                this->on_rightparen_token(tk, p_psm);
                return;
            case tokentype::tk_comma:
                this->on_comma_token(tk, p_psm);
                return;

                // all the not-yet-handled cases
            case tokentype::tk_leftparen:
            case tokentype::tk_lambda:
            case tokentype::tk_prompt:
            case tokentype::tk_capture:
            case tokentype::tk_perform:
            case tokentype::tk_on:
            case tokentype::tk_def:
            case tokentype::tk_deftype:
            case tokentype::tk_if:
            case tokentype::tk_symbol:
            case tokentype::tk_singleassign:
            case tokentype::tk_string:
            case tokentype::tk_f64:
            case tokentype::tk_i64:
            case tokentype::tk_bool:
            case tokentype::tk_semicolon:
            case tokentype::tk_invalid:
            case tokentype::tk_quote:
            case tokentype::tk_leftbracket:
            case tokentype::tk_rightbracket:
            case tokentype::tk_leftbrace:
            case tokentype::tk_rightbrace:
            case tokentype::tk_leftangle:
            case tokentype::tk_rightangle:
            case tokentype::tk_cmple:
            case tokentype::tk_cmpge:
            case tokentype::tk_dot:
            case tokentype::tk_doublecolon:
            case tokentype::tk_assign:
            case tokentype::tk_yields:
            case tokentype::tk_plus:
            case tokentype::tk_minus:
            case tokentype::tk_star:
            case tokentype::tk_slash:
            case tokentype::tk_cmpeq:
            case tokentype::tk_cmpne:
            case tokentype::tk_nil:
            case tokentype::tk_type:
            case tokentype::tk_then:
            case tokentype::tk_else:
            case tokentype::tk_let:
            case tokentype::tk_in:
            case tokentype::tk_end:
            case tokentype::N:
                break;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DExpectFormalArgSsm::on_colon_token(const Token & tk,
                                            ParserStateMachine * p_psm)
        {
            if (fstate_ == formalstatetype::formal_1) {
                this->fstate_ = formalstatetype::formal_2;

                DExpectTypeSsm::start(false /*!corrected*/, p_psm);

                /* control reenters via DExpectFormalArgSsm::on_parsed_typedescr() */
                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DExpectFormalArgSsm::on_rightparen_token(const Token & tk,
                                                 ParserStateMachine * p_psm)
        {
            if (fstate_ == formalstatetype::formal_1) {
                // formal with no type annotation

                assert(name_);

                p_psm->pop_ssm();
                p_psm->on_parsed_formal_with_token(name_, nullptr, tk);

                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DExpectFormalArgSsm::on_comma_token(const Token & tk,
                                            ParserStateMachine * p_psm)
        {
            if (fstate_ == formalstatetype::formal_1) {
                /* an unannotated formal that is NOT last: `lambda (a, b)`.
                 * Identical to on_rightparen_token -- the arglist re-dispatches
                 * the token and starts the next formal.  Without this arm the
                 * comma fell through to the error path, so a lambda with two
                 * or more unannotated formals did not parse at all
                 * (.xo-backlog/xo-reader2/issues/NN)
                 */
                assert(name_);

                p_psm->pop_ssm();
                p_psm->on_parsed_formal_with_token(name_, nullptr, tk);

                return;
            }

            Super::on_token(tk, p_psm);
        }

        void
        DExpectFormalArgSsm::on_parsed_symbol(std::string_view sym,
                                              ParserStateMachine * p_psm)
        {
            if (fstate_ == formalstatetype::formal_0) {
                // parsed symbol @c sym is stored in tokenizer memory;
                // must be copied to storage with expression lifetime,
                // hence call to intern_string()

                this->fstate_ = formalstatetype::formal_1;
                this->name_ = p_psm->intern_string(sym);
                return;
            }

            Super::on_parsed_symbol(sym, p_psm);
        }

        void
        DExpectFormalArgSsm::on_parsed_typedescr(TypeDescr td,
                                                 ParserStateMachine * p_psm)
        {
            if (fstate_ == formalstatetype::formal_2) {
                assert(name_);

                p_psm->pop_ssm();
                p_psm->on_parsed_formal(name_, td);

                return;
            }

            Super::on_parsed_typedescr(td, p_psm);
        }

#ifdef NOT_YET
        expect_formal_xs::expect_formal_xs()
            : exprstate(exprstatetype::expect_formal)
        {}

        void
        expect_formal_xs::on_symbol(const std::string & symbol_name,
                                    parserstatemachine * p_psm)
        {
            if (this->formalxs_type_ == formalstatetype::formal_0) {
                this->formalxs_type_ = formalstatetype::formal_1;
                this->result_.assign_name(symbol_name);
            } else {
                exprstate::on_symbol(symbol_name, p_psm);
            }
        }

        void
        expect_formal_xs::on_typedescr(TypeDescr td,
                                       parserstatemachine * p_psm)
        {
            if (this->formalxs_type_ == formalstatetype::formal_2) {
                this->result_.assign_td(td);

                std::unique_ptr<exprstate> self = p_psm->pop_exprstate();

                rp<Variable> var = Variable::make(result_.name(),
                                                  result_.td());

                p_psm->top_exprstate().on_formal(var, p_psm);
            } else {
                exprstate::on_typedescr(td, p_psm);
            }
        }
#endif

        void
        DExpectFormalArgSsm::pretty(xo::pp::PpSink & sink) const
        {
            const auto expect = this->get_expect_str();
            const auto name = (name_
                               ? std::string_view(*name_)
                               : std::string_view(""));

            /* PER-FIELD optional, so legacy's if/else COLLAPSES here -- the
             * opposite of DLambdaExpr, whose one condition gated the whole
             * struct and had to stay a branch.  :name is dropped when absent;
             * the other two always render.  Unquoted, as legacy had it.
             */
            sink.pretty_struct("DExpectFormalArgSsm",
                               field("fstate", fstate_),
                               field("expect", expect),
                               field("name", name, bool(name_)));
        }

        void
        DExpectFormalArgSsm::visit_gco_children(VisitReason,
                                                obj<AGCObjectVisitor>) noexcept
        {
            static_assert(!DUniqueString::is_gc_eligible());
        }

    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_VIA_CONVERSION(xo::scm::formalstatetype, xo::scm::formalstatetype_descr)
    }
} /*namespace xo*/


/* end DExpectFormalArgSsm.cpp */
