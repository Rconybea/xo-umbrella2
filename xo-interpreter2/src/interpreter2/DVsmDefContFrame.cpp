/** @file DVsmDefContFrame.cpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#include "VsmDefContFrame.hpp"
#include <xo/expression2/DefineExpr.hpp>
#include <xo/alloc2/Collector.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::mm::AGCObject;
    namespace scm {

        DVsmDefContFrame::DVsmDefContFrame(obj<AGCObject> parent,
                                           VsmInstr cont,
                                           DDefineExpr * def_expr)
                : parent_{parent},
                  cont_{cont},
                  def_expr_{def_expr}
        {}

        DVsmDefContFrame *
        DVsmDefContFrame::_make(obj<AAllocator> mm,
                               obj<AGCObject> parent,
                               VsmInstr cont,
                               DDefineExpr * def_expr)
        {
            void * mem = mm.alloc_for<DVsmDefContFrame>();

            return new (mem) DVsmDefContFrame(parent, cont, def_expr);
        }

        obj<AGCObject>
        DVsmDefContFrame::shallow_copy_with_parent(obj<AAllocator> mm,
                                                   obj<AGCObject> new_parent) const
        {
            return DVsmDefContFrame::make(mm, new_parent, cont_, def_expr_);
        }

        // gcobject facet

        DVsmDefContFrame *
        DVsmDefContFrame::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
        {
            return gc.std_move_for<DVsmDefContFrame>(this);
        }

        void
        DVsmDefContFrame::visit_gco_children(VisitReason reason,
                                             obj<AGCObjectVisitor> gc) noexcept
        {
            gc.visit_child(reason, &parent_);
            gc.visit_child(reason, &def_expr_);
        }

        // printable facet

        void
        DVsmDefContFrame::pretty(xo::pp::PpSink & sink) const
        {
            sink.pretty_struct("DVsmDefContFrame", field("cont", cont_));
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmDefContFrame.cpp */
