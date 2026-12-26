/** @file DPromptSsm.hpp
 *
 *  Author: Roland Conybeare
 **/

#pragma once

#include "xo/reader2/DSyntaxStateMachine.hpp"
#include <xo/expression2/DPromptExpr.hpp>
#include <xo/stringtable2/DUniqueString.hpp>

namespace xo {
    namespace scm {
        class ParserStateMachine;

        /**
         * @text
         *
         *   prompt name [on (v,k) expr] [on return (x) expr] in body-expr
         *  ^      ^     ^                                    ^  ^       ^
         *  |      |     pr_2:expect `on` or `in`              |  |       pr_8
         *  |      pr_1:expect_symbol                          |  pr_7
         *  pr_0                                               pr_2
         *
         *  pr_0 --on_prompt_token()--> pr_1
         *  pr_1 --on_parsed_symbol()--> pr_2
         *  pr_2 --on_token(tk_on)--> pr_3
         *  pr_3 --on_token(tk_leftparen)--> pr_5   (operation clause)
         *  pr_3 --on_token(tk_symbol "return")--> pr_4
         *  pr_4 --on_token(tk_leftparen)--> pr_6   (return clause)
         *  pr_5 --on_parsed_expression()--> pr_2   (on_expr_ assigned)
         *  pr_6 --on_parsed_expression()--> pr_2   (on_return_expr_ assigned)
         *  pr_2 --on_token(tk_in)--> pr_7
         *  pr_7 --on_parsed_expression()--> pr_8, and pops: (done)
         *
         *  The clauses are parsed by DLambdaSsm: `on (v, k) e` is
         *  `lambda (v, k) e` with the keyword elided, which reuses the formal
         *  arglist parse and -- load-bearing -- the local symtab push that
         *  BINDS v and k in the clause body.
         *
         *  Clauses precede the body because the body is the only non-optional
         *  part, and because trailing clauses would need a token of lookahead
         *  past the body: see .xo-backlog/delimited-continuations/issues/08.
         *
         * @endtext
         **/
        enum class promptstatetype {
            invalid = -1,

            pr_0,
            pr_1,
            pr_2,
            pr_3,
            pr_4,
            pr_5,
            pr_6,
            pr_7,
            pr_8,

            n_promptstatetype
        };

        extern const char *
        promptstatetype_descr(promptstatetype x);

        /** @class DPromptSsm
         *  @brief parsing state-machine for a prompt-expression
         *
         *  Assembles a DPromptExpr, which names the endpoint of a delimited
         *  continuation.  See .xo-backlog/delimited-continuations/issues/01
         **/
        class DPromptSsm : public DSyntaxStateMachine<DPromptSsm> {
        public:
            using Super = DSyntaxStateMachine<DPromptSsm>;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;
            using DArena = xo::mm::DArena;
            using TypeDescr = xo::reflect::TypeDescr;

        public:
            /** @defgroup scm-promptssm-ctors **/
            ///@{

            DPromptSsm();

            /** create instance using memory from @p parser_mm **/
            static obj<ASyntaxStateMachine,DPromptSsm> make(DArena & parser_mm);

            /** create instance using memory from @p parser_mm **/
            static DPromptSsm * _make(DArena & parser_mm);

            ///@}
            /** @defgroup scm-promptssm-methods **/
            ///@{

            static const char * ssm_classname() { return "DPromptSsm"; }

            static void start(ParserStateMachine * p_psm);

            /** update ssm on prompt keyword token @p tk,
             *  with overall parser state in @p p_psm
             **/
            void on_prompt_token(const Token & tk,
                                 ParserStateMachine * p_psm);

            /** update ssm on an `on` token: a handler clause follows **/
            void on_on_token(const Token & tk,
                             ParserStateMachine * p_psm);

            /** update ssm on an `in` token: the body follows **/
            void on_in_token(const Token & tk,
                             ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-promptssm-syntaxstatemachine-facet **/
            ///@{

            /** identify this nested state machine **/
            syntaxstatetype ssm_type() const noexcept;

            /** text describing expected/allowed input to this ssm in current
             *  state.  Intended to drive error messages
             **/
            std::string_view get_expect_str() const noexcept;

            /** update this ssm for incoming token @p tk **/
            void on_token(const Token & tk,
                          ParserStateMachine * p_psm);

            /** update this ssm when nested parser emits symbol @p sym:
             *  the prompt name
             **/
            void on_parsed_symbol(std::string_view sym,
                                  ParserStateMachine * p_psm);

            /** update this ssm when nested parser emits expression @p expr:
             *  the prompt body
             **/
            void on_parsed_expression(obj<AExpression> expr,
                                      ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-promptssm-printable-facet **/
            ///@{

            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

            ///@}
            /** @defgroup scm-promptssm-gc-support gc support methods **/
            ///@{

            /** gc support: visit gc-aware child pointers **/
            void visit_gco_children(VisitReason reason,
                                    obj<AGCObjectVisitor> gc) noexcept;

            ///@}

        private:
            /** parsing state-machine state **/
            promptstatetype prstate_ = promptstatetype::pr_0;

            /** prompt name, interned, once pr_1 completes **/
            const DUniqueString * prompt_name_ = nullptr;

            /** body expression, assigned immediately before this ssm pops **/
            obj<AExpression> body_;

            /** `on (v, k) ..` clause, a DLambdaExpr.  Empty unless given **/
            obj<AExpression> on_expr_;

            /** `on return (x) ..` clause, a DLambdaExpr.  Empty unless given **/
            obj<AExpression> on_return_expr_;
        };

    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_DECLARE(xo::scm::promptstatetype);
    }
} /*namespace xo*/

/* end DPromptSsm.hpp */
