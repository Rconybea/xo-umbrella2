/** @file IExpression_DPerformExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IExpression_DPerformExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IExpression_DPerformExpr.json5]
**/

#include "perform/IExpression_DPerformExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IExpression_DPerformExpr::extype(const DPerformExpr & self) noexcept -> exprtype
        {
            return self.extype();
        }

        auto
        IExpression_DPerformExpr::typeref(const DPerformExpr & self) noexcept -> TypeRef
        {
            return self.typeref();
        }

        auto
        IExpression_DPerformExpr::valuetype(const DPerformExpr & self) noexcept -> TypeDescr
        {
            return self.valuetype();
        }

        auto
        IExpression_DPerformExpr::assign_valuetype(DPerformExpr & self, TypeDescr td) noexcept -> void
        {
            self.assign_valuetype(td);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IExpression_DPerformExpr.cpp */
