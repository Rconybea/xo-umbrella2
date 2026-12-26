/** @file DVsmPerformContFrame.cpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#include "VsmPerformContFrame.hpp"
#include <xo/expression2/PerformExpr.hpp>
#include <xo/alloc2/Collector.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::mm::AGCObject;
    namespace scm {

        DVsmPerformContFrame::DVsmPerformContFrame(obj<AGCObject> parent,
                                           VsmInstr cont,
                                           DPerformExpr * perform_expr)
                : parent_{parent},
                  cont_{cont},
                  perform_expr_{perform_expr}
        {}

        DVsmPerformContFrame *
        DVsmPerformContFrame::_make(obj<AAllocator> mm,
                               obj<AGCObject> parent,
                               VsmInstr cont,
                               DPerformExpr * perform_expr)
        {
            void * mem = mm.alloc_for<DVsmPerformContFrame>();

            return new (mem) DVsmPerformContFrame(parent, cont, perform_expr);
        }

        obj<AGCObject>
        DVsmPerformContFrame::shallow_copy_with_parent(obj<AAllocator> mm,
                                                   obj<AGCObject> new_parent) const
        {
            return DVsmPerformContFrame::make(mm, new_parent, cont_, perform_expr_);
        }

        // gcobject facet

        DVsmPerformContFrame *
        DVsmPerformContFrame::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
        {
            return gc.std_move_for<DVsmPerformContFrame>(this);
        }

        void
        DVsmPerformContFrame::visit_gco_children(VisitReason reason,
                                             obj<AGCObjectVisitor> gc) noexcept
        {
            gc.visit_child(reason, &parent_);
            gc.visit_child(reason, &perform_expr_);
        }

        // printable facet

        void
        DVsmPerformContFrame::pretty(xo::pp::PpSink & sink) const
        {
            sink.pretty_struct("DVsmPerformContFrame", field("cont", cont_));
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmPerformContFrame.cpp */
