/** @file IExpression_DPromptExpr.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IExpression_DPromptExpr.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IExpression_DPromptExpr.json5]
**/

#include "prompt/IExpression_DPromptExpr.hpp"

namespace xo {
    namespace scm {
        auto
        IExpression_DPromptExpr::extype(const DPromptExpr & self) noexcept -> exprtype
        {
            return self.extype();
        }

        auto
        IExpression_DPromptExpr::typeref(const DPromptExpr & self) noexcept -> TypeRef
        {
            return self.typeref();
        }

        auto
        IExpression_DPromptExpr::valuetype(const DPromptExpr & self) noexcept -> TypeDescr
        {
            return self.valuetype();
        }

        auto
        IExpression_DPromptExpr::assign_valuetype(DPromptExpr & self, TypeDescr td) noexcept -> void
        {
            self.assign_valuetype(td);
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end IExpression_DPromptExpr.cpp */
