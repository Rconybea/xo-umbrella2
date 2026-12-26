/** @file IPrintable_DPerformExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IPrintable_DPerformExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IPrintable_DPerformExpr.json5]
**/

#include "perform/IPrintable_DPerformExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IPrintable_DPerformExpr::pretty(const DPerformExpr & self, PpSink & sink) -> void
        {
            self.pretty(sink);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IPrintable_DPerformExpr.cpp */
