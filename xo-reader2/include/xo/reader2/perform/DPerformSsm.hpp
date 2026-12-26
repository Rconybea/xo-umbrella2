/** @file DPerformSsm.hpp
 *
 *  Author: Roland Conybeare
 **/

#pragma once

#include "xo/reader2/DSyntaxStateMachine.hpp"
#include <xo/expression2/DPerformExpr.hpp>
#include <xo/stringtable2/DUniqueString.hpp>

namespace xo {
    namespace scm {
        class ParserStateMachine;

        /**
         * @text
         *
         *   perform name value-expr
         *  ^      ^    ^         ^
         *  |      |    |         pf_3 = (done)
         *  |      |    pf_2:expect_rhs_expression
         *  |      pf_1:expect_symbol
         *  pf_0
         *
         *  pf_0 --on_perform_token()--> pf_1
         *  pf_1 --on_parsed_symbol()--> pf_2
         *  pf_2 --on_parsed_expression_with_token()--> pf_3, pops, and
         *       FORWARDS the terminating token: the `;` that ended the value
         *       belongs to whatever encloses the perform
         *
         * @endtext
         **/
        enum class performstatetype {
            invalid = -1,

            pf_0,
            pf_1,
            pf_2,
            pf_3,

            n_performstatetype
        };

        extern const char *
        performstatetype_descr(performstatetype x);

        /** @class DPerformSsm
         *  @brief parsing state-machine for a perform-expression
         *
         *  Assembles a DPerformExpr, which performs the delimited continuation
         *  ending at a named prompt.  See
         *  .xo-backlog/delimited-continuations/issues/05
         **/
        class DPerformSsm : public DSyntaxStateMachine<DPerformSsm> {
        public:
            using Super = DSyntaxStateMachine<DPerformSsm>;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;
            using DArena = xo::mm::DArena;
            using TypeDescr = xo::reflect::TypeDescr;

        public:
            /** @defgroup scm-performssm-ctors **/
            ///@{

            DPerformSsm();

            /** create instance using memory from @p parser_mm **/
            static obj<ASyntaxStateMachine,DPerformSsm> make(DArena & parser_mm);

            /** create instance using memory from @p parser_mm **/
            static DPerformSsm * _make(DArena & parser_mm);

            ///@}
            /** @defgroup scm-performssm-methods **/
            ///@{

            static const char * ssm_classname() { return "DPerformSsm"; }

            static void start(ParserStateMachine * p_psm);

            /** update ssm on perform keyword token @p tk,
             *  with overall parser state in @p p_psm
             **/
            void on_perform_token(const Token & tk,
                                ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-performssm-syntaxstatemachine-facet **/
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
             *  the name of the prompt whose handler to reach
             **/
            void on_parsed_symbol(std::string_view sym,
                                  ParserStateMachine * p_psm);

            /** update this ssm when the nested parser emits the value
             *  expression along with the token that terminated it
             **/
            void on_parsed_expression_with_token(obj<AExpression> expr,
                                                 const Token & tk,
                                                 ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-performssm-printable-facet **/
            ///@{

            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

            ///@}
            /** @defgroup scm-performssm-gc-support gc support methods **/
            ///@{

            /** gc support: visit gc-aware child pointers **/
            void visit_gco_children(VisitReason reason,
                                    obj<AGCObjectVisitor> gc) noexcept;

            ///@}

        private:
            /** parsing state-machine state **/
            performstatetype pfstate_ = performstatetype::pf_0;

            /** prompt name, interned, once pf_1 completes **/
            const DUniqueString * prompt_name_ = nullptr;

            /** value expression, assigned immediately before this ssm pops **/
            obj<AExpression> value_expr_;
        };

    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_DECLARE(xo::scm::performstatetype);
    }
} /*namespace xo*/

/* end DPerformSsm.hpp */
