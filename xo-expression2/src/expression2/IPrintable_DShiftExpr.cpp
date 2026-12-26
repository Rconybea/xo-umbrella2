/** @file IPrintable_DShiftExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IPrintable_DShiftExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IPrintable_DShiftExpr.json5]
**/

#include "shift/IPrintable_DShiftExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IPrintable_DShiftExpr::pretty(const DShiftExpr & self, PpSink & sink) -> void
        {
            self.pretty(sink);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IPrintable_DShiftExpr.cpp */
