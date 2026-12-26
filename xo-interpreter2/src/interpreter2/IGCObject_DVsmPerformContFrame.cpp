/** @file IGCObject_DVsmPerformContFrame.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IGCObject_DVsmPerformContFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IGCObject_DVsmPerformContFrame.json5]
**/

#include "perform/IGCObject_DVsmPerformContFrame.hpp"

namespace xo {
    namespace scm {
        auto
        IGCObject_DVsmPerformContFrame::gco_shallow_move(DVsmPerformContFrame & self, obj<AGCObjectVisitor> gc) noexcept -> Opaque
        {
            return self.gco_shallow_move(gc);
        }
        auto
        IGCObject_DVsmPerformContFrame::visit_gco_children(DVsmPerformContFrame & self, VisitReason reason, obj<AGCObjectVisitor> fn) noexcept -> void
        {
            self.visit_gco_children(reason, fn);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IGCObject_DVsmPerformContFrame.cpp */
