/** @file DVsmIfElseContFrame.cpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#include "VsmIfElseContFrame.hpp"
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::mm::AGCObject;
    namespace scm {

        DVsmIfElseContFrame::DVsmIfElseContFrame(obj<AGCObject> parent,
                                                 VsmInstr cont,
                                                 DIfElseExpr * ifelse_expr)
                : parent_{parent},
                  cont_{cont},
                  ifelse_expr_{ifelse_expr}
        {}

        DVsmIfElseContFrame *
        DVsmIfElseContFrame::_make(obj<AAllocator> mm,
                                   obj<AGCObject> parent,
                                   VsmInstr cont,
                                   DIfElseExpr * seq_expr)
        {
            void * mem = mm.alloc_for<DVsmIfElseContFrame>();

            return new (mem) DVsmIfElseContFrame(parent, cont, seq_expr);
        }

        // vsmframe facet

        obj<AGCObject>
        DVsmIfElseContFrame::shallow_copy_with_parent(obj<AAllocator> mm,
                                                      obj<AGCObject> new_parent) const
        {
            return DVsmIfElseContFrame::make(mm, new_parent, cont_, ifelse_expr_);
        }

        // gcobject facet

        DVsmIfElseContFrame *
        DVsmIfElseContFrame::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
        {
            return gc.std_move_for<DVsmIfElseContFrame>(this);
        }

        void
        DVsmIfElseContFrame::visit_gco_children(VisitReason reason,
                                                obj<AGCObjectVisitor> gc) noexcept
        {
            gc.visit_child(reason, &parent_);
            gc.visit_child(reason, &ifelse_expr_);
        }

        // printable facet

        void
        DVsmIfElseContFrame::pretty(xo::pp::PpSink & sink) const
        {
            sink.pretty_struct("DVsmIfElseContFrame", field("cont", cont_));
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmIfElseContFrame.cpp */
