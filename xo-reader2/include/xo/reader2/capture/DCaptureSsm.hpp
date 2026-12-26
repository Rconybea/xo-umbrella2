/** @file DCaptureSsm.hpp
 *
 *  Author: Roland Conybeare
 **/

#pragma once

#include "xo/reader2/DSyntaxStateMachine.hpp"
#include <xo/expression2/DCaptureExpr.hpp>
#include <xo/stringtable2/DUniqueString.hpp>

namespace xo {
    namespace scm {
        class ParserStateMachine;

        /**
         * @text
         *
         *   capture name
         *  ^     ^   ^
         *  |     |   ca_2 = (done)
         *  |     ca_1:expect_symbol
         *  ca_0
         *
         *  ca_0 --on_capture_token()--> ca_1
         *  ca_1 --on_parsed_symbol()--> ca_2, and pops: (done)
         *
         * @endtext
         *
         *  Note there is no body: a capture is complete once its name is in.
         *  That makes it the first expression ssm to finish inside
         *  on_parsed_symbol() rather than on_parsed_expression().
         **/
        enum class capturestatetype {
            invalid = -1,

            ca_0,
            ca_1,
            ca_2,

            n_capturestatetype
        };

        extern const char *
        capturestatetype_descr(capturestatetype x);

        /** @class DCaptureSsm
         *  @brief parsing state-machine for a capture-expression
         *
         *  Assembles a DCaptureExpr, which captures the delimited continuation
         *  ending at a named prompt.  See
         *  .xo-backlog/delimited-continuations/issues/05
         **/
        class DCaptureSsm : public DSyntaxStateMachine<DCaptureSsm> {
        public:
            using Super = DSyntaxStateMachine<DCaptureSsm>;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;
            using DArena = xo::mm::DArena;
            using TypeDescr = xo::reflect::TypeDescr;

        public:
            /** @defgroup scm-capturessm-ctors **/
            ///@{

            DCaptureSsm();

            /** create instance using memory from @p parser_mm **/
            static obj<ASyntaxStateMachine,DCaptureSsm> make(DArena & parser_mm);

            /** create instance using memory from @p parser_mm **/
            static DCaptureSsm * _make(DArena & parser_mm);

            ///@}
            /** @defgroup scm-capturessm-methods **/
            ///@{

            static const char * ssm_classname() { return "DCaptureSsm"; }

            static void start(ParserStateMachine * p_psm);

            /** update ssm on capture keyword token @p tk,
             *  with overall parser state in @p p_psm
             **/
            void on_capture_token(const Token & tk,
                                ParserStateMachine * p_psm);

            ///@}
            /** @defgroup scm-capturessm-syntaxstatemachine-facet **/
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
            /** @defgroup scm-capturessm-printable-facet **/
            ///@{

            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

            ///@}
            /** @defgroup scm-capturessm-gc-support gc support methods **/
            ///@{

            /** gc support: visit gc-aware child pointers **/
            void visit_gco_children(VisitReason reason,
                                    obj<AGCObjectVisitor> gc) noexcept;

            ///@}

        private:
            /** parsing state-machine state **/
            capturestatetype castate_ = capturestatetype::ca_0;

            /** prompt name, interned, once ca_1 completes **/
            const DUniqueString * prompt_name_ = nullptr;
        };

    } /*namespace scm*/

    namespace pp {
        XO_PRETTIFIER_DECLARE(xo::scm::capturestatetype);
    }
} /*namespace xo*/

/* end DCaptureSsm.hpp */
