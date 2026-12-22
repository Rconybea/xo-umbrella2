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
         *   prompt name body-expr ;
         *  ^      ^    ^         ^
         *  |      |    |         pr_3
         *  |      |    pr_2:expect_rhs_expression
         *  |      pr_1:expect_symbol
         *  pr_0
         *
         *  pr_0 --on_prompt_token()--> pr_1
         *  pr_1 --on_parsed_symbol()--> pr_2
         *  pr_2 --on_parsed_expression()--> pr_3
         *  pr_3 --on_semicolon_token()--> (done)
         *
         *  Note there is deliberately no on_leftbrace_token() here: the body
         *  of `prompt k { .. }` is parsed by DExpectExprSsm, which consumes
         *  the brace itself (DExpectExprSsm.cpp, tk_leftbrace).  Keeping the
         *  brace out of this machine is what makes the body "a separately
         *  parsed nested expression" -- see
         *  .xo-backlog/delimited-continuations/spec.md, resolved question 1.
         *
         * @endtext
         **/
        enum class promptstatetype {
            invalid = -1,

            pr_0,
            pr_1,
            pr_2,
            pr_3,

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
        };

    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_DECLARE(xo::scm::promptstatetype);
    }
} /*namespace xo*/

/* end DPromptSsm.hpp */
