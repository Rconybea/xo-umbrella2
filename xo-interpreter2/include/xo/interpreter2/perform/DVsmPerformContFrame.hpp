/** @file DVsmPerformContFrame.hpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#pragma once

#include "VsmInstr.hpp"
#include <xo/expression2/PerformExpr.hpp>
#include <xo/alloc2/GCObject.hpp>

namespace xo {
    namespace scm {
        /** @brief Saved VSM state during evaluation of a PerformExpr
         **/
        class DVsmPerformContFrame {
        public:
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;
            using AGCObject = xo::mm::AGCObject;

        public:
            /** @defgroup scm-vsmperformcontframe-ctors constructors **/
            ///@{

            DVsmPerformContFrame(obj<AGCObject> parent,
                             VsmInstr cont,
                             DPerformExpr * perform_expr);

            /** create instance using memory from allocator @p mm **/
            static DVsmPerformContFrame * _make(obj<AAllocator> mm,
                                            obj<AGCObject> parent_stack,
                                            VsmInstr cont,
                                            DPerformExpr * perform_expr);

            /** create instance using memory from allocator @p mm **/
            template <typename Facet = AGCObject>
            static obj<Facet,DVsmPerformContFrame> make(obj<AAllocator> mm,
                                                    obj<AGCObject> parent_stack,
                                                    VsmInstr cont,
                                                    DPerformExpr * perform_expr) {
                return obj<Facet,DVsmPerformContFrame>(_make(mm, parent_stack, cont, perform_expr));
            }

            ///@}
            /** @defgroup scm-vsmperformcontframe-access-methods access methods **/
            ///@{

            obj<AGCObject> parent() const noexcept { return parent_; }
            VsmInstr cont() const noexcept { return cont_; }
            DPerformExpr * perform_expr() const noexcept { return perform_expr_; }

            ///@}
            /** @defgroup scm-vsmperformcontframe-general-methods general methods **/
            ///@{

            ///@}
            /** @defgroup scm-vsmperformcontframe-gcobject-facet gcobject facet **/
            ///@{

            /** copy this frame from @p mm, with @p new_parent as the copy's
             *  parent link.  See AVsmFrame
             **/
            obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm,
                                                    obj<AGCObject> new_parent) const;

            DVsmPerformContFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
            void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;

            ///@}
            /** @defgrouop scm-vsmseqcontframe-printable-facet printable facet **/
            ///@{

            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

            ///@}

        private:
            /** @defgroup scm-vsmperformcontframe-members member variables **/
            ///@{

            /** saved VSM stack; restore when this frame consumed **/
            obj<AGCObject> parent_;
            /** saved continuation; restore when this frame consumed **/
            VsmInstr cont_;
            /** saved expr. evaluate elements of this sequence in order **/
            DPerformExpr * perform_expr_ = nullptr;

            ///@}
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmPerformContFrame.hpp */
