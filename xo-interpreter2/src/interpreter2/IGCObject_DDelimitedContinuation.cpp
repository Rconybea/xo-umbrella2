/** @file IGCObject_DDelimitedContinuation.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IGCObject_DDelimitedContinuation.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IGCObject_DDelimitedContinuation.json5]
**/

#include "delimited/IGCObject_DDelimitedContinuation.hpp"

namespace xo {
    namespace scm {
        auto
        IGCObject_DDelimitedContinuation::gco_shallow_move(DDelimitedContinuation & self, obj<AGCObjectVisitor> gc) noexcept -> Opaque
        {
            return self.gco_shallow_move(gc);
        }
        auto
        IGCObject_DDelimitedContinuation::visit_gco_children(DDelimitedContinuation & self, VisitReason reason, obj<AGCObjectVisitor> fn) noexcept -> void
        {
            self.visit_gco_children(reason, fn);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IGCObject_DDelimitedContinuation.cpp */
