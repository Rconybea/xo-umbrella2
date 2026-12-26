/** @file IExpression_DCaptureExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IExpression_DCaptureExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IExpression_DCaptureExpr.json5]
**/

#include "capture/IExpression_DCaptureExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IExpression_DCaptureExpr::extype(const DCaptureExpr & self) noexcept -> exprtype
        {
            return self.extype();
        }

        auto
        IExpression_DCaptureExpr::typeref(const DCaptureExpr & self) noexcept -> TypeRef
        {
            return self.typeref();
        }

        auto
        IExpression_DCaptureExpr::valuetype(const DCaptureExpr & self) noexcept -> TypeDescr
        {
            return self.valuetype();
        }

        auto
        IExpression_DCaptureExpr::assign_valuetype(DCaptureExpr & self, TypeDescr td) noexcept -> void
        {
            self.assign_valuetype(td);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IExpression_DCaptureExpr.cpp */
