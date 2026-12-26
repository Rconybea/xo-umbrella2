/** @file DShiftSsm.hpp
 *
 *  Author: Roland Conybeare
 **/

#pragma once

#include "xo/reader2/DSyntaxStateMachine.hpp"
#include <xo/expression2/DShiftExpr.hpp>
#include <xo/stringtable2/DUniqueString.hpp>

namespace xo {
    namespace scm {
        class ParserStateMachine;

        /**
         * @text
         *
         *   shift name
         *  ^     ^   ^
         *  |     |   sh_2 = (done)
         *  |     sh_1:expect_symbol
         *  sh_0
         *
         *  sh_0 --on_shift_token()--> sh_1
         *  sh_1 --on_parsed_symbol()--> sh_2, and pops: (done)
         *
         * @endtext
         *
         *  Note there is no body: a shift is complete once its name is in.
         *  That makes it the first expression ssm to finish inside
         *  on_parsed_symbol() rather than on_parsed_expression().
         **/
        enum class shiftstatetype {
            invalid = -1,

            sh_0,
            sh_1,
            sh_2,

            n_shiftstatetype
        };

        extern const char *
        shiftstatetype_descr(shiftstatetype x);

        /** @class DShiftSsm
         *  @brief parsing state-machine for a shift-expression
         *
         *  Assembles a DShiftExpr, which captures the delimited continuation
         *  ending at a named prompt.  See
         *  .xo-backlog/delimited-continuations/issues/05
         **/
        class DShiftSsm : public DSyntaxStateMachine<DShiftSsm> {
        public:
            using Super = DSyntaxStateMachine<DShiftSsm>;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;
            using DArena = xo::mm::DArena;
            using TypeDescr = xo::reflect::TypeDescr;

        public:
            /** @defgroup scm-shiftssm-ctors **/
            ///@{

            DShiftSsm();

            /** create instance using memory from @p parser_mm **/
            static obj<ASyntaxStateMachine,DShiftSsm> make(DArena & parser_mm);

            /** create instance using memory from @p parser_mm **/
            static DShiftSsm * _make(DArena & parser_mm);

            ///@}
            /** @defgroup scm-shiftssm-methods **/
            ///@{

            static const char * ssm_classname() { return "DShiftSsm"; }

            static void start(ParserStateMachine * p_psm);

            /** update ssm on shift keyword token @p tk,
             *  with overall parser state in @p p_psm
             **/
            void on_shift_token(const Token & tk,
                                ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-shiftssm-syntaxstatemachine-facet **/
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
             *  the name of the prompt to cut at.  Completes this ssm
             **/
            void on_parsed_symbol(std::string_view sym,
                                  ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-shiftssm-printable-facet **/
            ///@{

            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

            ///@}
            /** @defgroup scm-shiftssm-gc-support gc support methods **/
            ///@{

            /** gc support: visit gc-aware child pointers **/
            void visit_gco_children(VisitReason reason,
                                    obj<AGCObjectVisitor> gc) noexcept;

            ///@}

        private:
            /** parsing state-machine state **/
            shiftstatetype shstate_ = shiftstatetype::sh_0;

            /** prompt name, interned, once sh_1 completes **/
            const DUniqueString * prompt_name_ = nullptr;
        };

    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_DECLARE(xo::scm::shiftstatetype);
    }
} /*namespace xo*/

/* end DShiftSsm.hpp */
