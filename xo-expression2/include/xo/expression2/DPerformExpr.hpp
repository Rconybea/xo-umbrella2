/** @file DPerformExpr.hpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#pragma once

#include "DUniqueString.hpp"
#include "Expression.hpp"
#include "exprtype.hpp"
#include <xo/stringtable2/DUniqueString.hpp>
#include <xo/alloc2/GCObjectVisitor.hpp>

namespace xo::scm {

    /** @class DPerformExpr
     *  @brief Send a value to a named prompt's handler
     *
     *  `perform n v` evaluates @ref value_expr(), ABANDONS the delimited
     *  context out to the prompt named @ref name(), and applies that prompt's
     *  `on (v, k)` clause to the value and to the abandoned segment as a
     *  resumption.
     *
     *  The abandonment is what distinguishes this from @ref DCaptureExpr,
     *  which captures the same segment and lets control carry on through it.
     *  Without it a handler could obtain a resumption but never take control
     *  away from the performer, so an effect operation could not be handled.
     *
     *  Like a capture, the name REFERS to a delimiter rather than binding one,
     *  so a name absent from the vsm prompt stack -- or a prompt carrying no
     *  `on` clause -- is a runtime error, not a parse error.
     **/
    class DPerformExpr {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using VisitReason = xo::mm::VisitReason;
        using AAllocator = xo::mm::AAllocator;
        using TypeDescr = xo::reflect::TypeDescr;

    public:
        /** @defgroup scm-performexpr-constructors **/
        ///@{

        DPerformExpr(TypeRef perform_tref,
                     const DUniqueString * prompt_name,
                     obj<AExpression> value_expr);

        /** create perform expression using memory from @p mm.
         *  @p prompt_name and @p value_expr can be null
         **/
        static obj<AExpression,DPerformExpr> make(obj<AAllocator> mm,
                                                  const DUniqueString * prompt_name,
                                                  obj<AExpression> value_expr);

        /** create instance, using memory from @p mm **/
        static DPerformExpr * _make(obj<AAllocator> mm,
                                    const DUniqueString * prompt_name,
                                    obj<AExpression> value_expr);

        /** create empty skeleton.  May rely on this for parsing **/
        static obj<AExpression,DPerformExpr> make_empty(obj<AAllocator> mm);

        /** create empty skeleton.  May rely on this for parsing **/
        static DPerformExpr * _make_empty(obj<AAllocator> mm);

        ///@}
        /** @defgroup scm-performexpr-access-methods **/
        ///@{

        /** name of the prompt whose handler this reaches **/
        const DUniqueString * name() const noexcept;

        /** the value handed to that handler **/
        obj<AExpression> value_expr() const noexcept;

        /** assign the value expression.  Separate from the ctor because the
         *  parser reaches the name first
         **/
        void assign_value_expr(obj<AExpression> x) noexcept;

        ///@}
        /** @defgroup scm-performexpr-expression-facet **/
        ///@{

        exprtype extype() const noexcept;
        TypeRef typeref() const noexcept;
        TypeDescr valuetype() const noexcept;
        void assign_valuetype(TypeDescr td) noexcept;

        ///@}
        /** @defgroup scm-performexpr-printable-facet **/
        ///@{

        /** structured pretty-printing: render this perform into @p sink **/
        void pretty(xo::pp::PpSink & sink) const;

        ///@}
        /** @defgroup scm-performexpr-gcobject-facet **/
        ///@{

        DPerformExpr * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
        void visit_gco_children(VisitReason reason,
                                obj<AGCObjectVisitor> gc) noexcept;

        ///@}

    private:
        /** expression value always has type consistent with this description.
         *
         *  The value of a perform is whatever its handler returns, so it is
         *  not known from the perform expression alone
         **/
        TypeRef typeref_;

        /** name of the prompt this perform reaches **/
        const DUniqueString * prompt_name_ = nullptr;

        /** expression for the value handed to the handler.  Evaluated BEFORE
         *  the context is abandoned, hence in the performer's environment
         **/
        obj<AExpression> value_expr_;
    };

} /*namespace xo::scm*/

/* end DPerformExpr.hpp */
