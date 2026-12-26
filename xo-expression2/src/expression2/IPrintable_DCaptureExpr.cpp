/** @file IPrintable_DCaptureExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IPrintable_DCaptureExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IPrintable_DCaptureExpr.json5]
**/

#include "capture/IPrintable_DCaptureExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IPrintable_DCaptureExpr::pretty(const DCaptureExpr & self, PpSink & sink) -> void
        {
            self.pretty(sink);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IPrintable_DCaptureExpr.cpp */
