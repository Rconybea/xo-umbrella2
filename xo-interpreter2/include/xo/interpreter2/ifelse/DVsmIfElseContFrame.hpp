/** @file DVsmIfElseContFrame.hpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#pragma once

#include "VsmInstr.hpp"
#include <xo/expression2/IfElseExpr.hpp>
#include <xo/alloc2/GCObject.hpp>

namespace xo {
    namespace scm {
        /** @brief saved VSM state during evaluation of a SequenceExpr
         **/
        class DVsmIfElseContFrame {
        public:
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using AGCObject = xo::mm::AGCObject;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;

        public:
            /** @defgroup scm-vsmevalsequenceframe-ctors constructors **/
            ///@{

            DVsmIfElseContFrame(obj<AGCObject> parent,
                                VsmInstr cont,
                                DIfElseExpr * ifelse_expr);

            /** create instance using memory from allocator @p mm **/
            static DVsmIfElseContFrame * _make(obj<AAllocator> mm,
                                               obj<AGCObject> parent,
                                               VsmInstr cont,
                                               DIfElseExpr * ifelse_expr);

            /** create instance using memory from allocator @p mm **/
            template <typename Facet = AGCObject>
            static obj<Facet,DVsmIfElseContFrame> make(obj<AAllocator> mm,
                                                       obj<AGCObject> parent,
                                                       VsmInstr cont,
                                                       DIfElseExpr * ifelse_expr) {
                return obj<Facet,DVsmIfElseContFrame>(_make(mm, parent, cont, ifelse_expr));
            }

            ///@}
            /** @defgroup scm-vsmevalsequenceframe-access-methods access methods **/
            ///@{

            obj<AGCObject> parent() const noexcept { return parent_; }
            VsmInstr cont() const noexcept { return cont_; }
            DIfElseExpr * ifelse_expr() const noexcept { return ifelse_expr_; }

            ///@}
            /** @defgroup scm-vsmevalsequenceframe-general-methods general methods **/
            ///@{

            ///@}
            /** @defgroup scm-vsmifelsecontframe-vsmframe-facet vsmframe facet **/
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

            DVsmIfElseContFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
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
            DIfElseExpr * ifelse_expr_ = nullptr;

            ///@}
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmIfElseContFrame.hpp */
