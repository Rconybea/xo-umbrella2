/** @file IGCObject_DShiftExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IGCObject_DShiftExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IGCObject_DShiftExpr.json5]
**/

#include "shift/IGCObject_DShiftExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IGCObject_DShiftExpr::gco_shallow_move(DShiftExpr & self, obj<AGCObjectVisitor> gc) noexcept -> Opaque
        {
            return self.gco_shallow_move(gc);
        }
        auto
        IGCObject_DShiftExpr::visit_gco_children(DShiftExpr & self, VisitReason reason, obj<AGCObjectVisitor> fn) noexcept -> void
        {
            self.visit_gco_children(reason, fn);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IGCObject_DShiftExpr.cpp */
