/** @file DVsmSeqContFrame.hpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#pragma once

#include "VsmInstr.hpp"
#include <xo/expression2/SequenceExpr.hpp>
#include <xo/alloc2/GCObject.hpp>

namespace xo {
    namespace scm {
        /** @brief saved VSM state during evaluation of a SequenceExpr
         **/
        class DVsmSeqContFrame {
        public:
            using AGCObject = xo::mm::AGCObject;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;

        public:
            /** @defgroup scm-vsmevalsequenceframe-ctors constructors **/
            ///@{

            DVsmSeqContFrame(obj<AGCObject> parent,
                                  VsmInstr cont,
                                  DSequenceExpr * seq_expr,
                                  uint32_t i_seq);

            /** create instance using memory from allocator @p mm **/
            static DVsmSeqContFrame * _make(obj<AAllocator> mm,
                                            obj<AGCObject> parent,
                                            VsmInstr cont,
                                            DSequenceExpr * seq_expr,
                                            uint32_t i_seq);

            /** create instance using memory from allocator @p mm **/
            template <typename Facet = AGCObject>
            static obj<Facet,DVsmSeqContFrame> make(obj<AAllocator> mm,
                                                    obj<AGCObject> parent,
                                                    VsmInstr cont,
                                                    DSequenceExpr * seq_expr,
                                                    uint32_t i_seq) {
                return obj<Facet,DVsmSeqContFrame>(_make(mm, parent, cont, seq_expr, i_seq));
            }

            ///@}
            /** @defgroup scm-vsmevalsequenceframe-access-methods access methods **/
            ///@{

            obj<AGCObject> parent() const noexcept { return parent_; }
            VsmInstr cont() const noexcept { return cont_; }
            DSequenceExpr * seq_expr() const noexcept { return seq_expr_; }
            uint32_t i_seq() const noexcept { return i_seq_; }

            ///@}
            /** @defgroup scm-vsmevalsequenceframe-general-methods general methods **/
            ///@{

            uint32_t incr_i_seq() noexcept { return ++(this->i_seq_); }

            ///@}
            /** @defgroup scm-vsmseqcontframe-vsmframe-facet vsmframe facet **/
            ///@{

            /* note: parent() above already serves AVsmFrame::parent() */

            /** copy this frame from @p mm, with @p new_parent as the copy's
             *  parent link.  See AVsmFrame
             **/
            obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm,
                                                    obj<AGCObject> new_parent) const;

            ///@}
            /** @defgroup scm-vsmevalsequenceframe-gcobject-facet gcobject facet **/
            ///@{

            DVsmSeqContFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
            void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;

            ///@}
            /** @defgrouop scm-vsmseqcontframe-printable-facet printable facet **/
            ///@{


            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

            ///@}

        private:
            /** @defgroup scm-vsmevalsequenceframe-members member variables **/
            ///@{

            /** saved VSM stack; restore when this frame consumed **/
            obj<AGCObject> parent_;
            /** saved continuation; restore when this frame consumed **/
            VsmInstr cont_;
            /** saved expr. evaluate elements of this sequence in order **/
            DSequenceExpr * seq_expr_ = nullptr;
            /** current sequence element being evaluated **/
            uint32_t i_seq_ = 0;

            ///@}
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmSeqContFrame.hpp */
