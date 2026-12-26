/** @file IExpression_DShiftExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IExpression_DShiftExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IExpression_DShiftExpr.json5]
**/

#include "shift/IExpression_DShiftExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IExpression_DShiftExpr::extype(const DShiftExpr & self) noexcept -> exprtype
        {
            return self.extype();
        }

        auto
        IExpression_DShiftExpr::typeref(const DShiftExpr & self) noexcept -> TypeRef
        {
            return self.typeref();
        }

        auto
        IExpression_DShiftExpr::valuetype(const DShiftExpr & self) noexcept -> TypeDescr
        {
            return self.valuetype();
        }

        auto
        IExpression_DShiftExpr::assign_valuetype(DShiftExpr & self, TypeDescr td) noexcept -> void
        {
            self.assign_valuetype(td);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IExpression_DShiftExpr.cpp */
