/** @file IPrintable_DDelimitedContinuation.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IPrintable_DDelimitedContinuation.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IPrintable_DDelimitedContinuation.json5]
**/

#include "delimited/IPrintable_DDelimitedContinuation.hpp"

namespace xo {
    namespace scm {
        auto
        IPrintable_DDelimitedContinuation::pretty(const DDelimitedContinuation & self, PpSink & sink) -> void
        {
            self.pretty(sink);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IPrintable_DDelimitedContinuation.cpp */
