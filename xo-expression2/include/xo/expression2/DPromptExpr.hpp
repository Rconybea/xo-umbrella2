/** @file DPromptExpr.hpp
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

    /** @class DPromptExpr
     *  @brief Names the endpoint of a delimited continuation
     *
     *  A PromptExpr marks the named endpoint of a delimited continuation.
     *  A matching CaptureExpr marks the beginning of that continuation,
     *  see CaptureExpr
     **/
    class DPromptExpr {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using VisitReason = xo::mm::VisitReason;
        using AAllocator = xo::mm::AAllocator;
        using TypeDescr = xo::reflect::TypeDescr;

    public:
        /** @defgroup scm-promptexpr-constructors **/
        ///@{

        DPromptExpr(TypeRef prompt_tref,
                    const DUniqueString * prompt_name,
                    obj<AExpression> body);

        /** create prompt expression using memory from @p mm
         *  @p prompt_name and @p body_expr can be nullptr
         **/
        static obj<AExpression,DPromptExpr> make(obj<AAllocator> mm,
                                                 const DUniqueString * prompt_name,
                                                 obj<AExpression> body_expr);

        /** create instance, using memory from @p mm **/
        static DPromptExpr * _make(obj<AAllocator> mm,
                                  const DUniqueString * prompt_name,
                                  obj<AExpression> body_expr);

        /** create empty skeleton.  May reley on this for parsing **/
        static obj<AExpression,DPromptExpr> make_empty(obj<AAllocator> mm);

        /** create empty skeleton.  May rely on this for parsing **/
        static DPromptExpr * _make_empty(obj<AAllocator> mm);

        ///@}
        /** @defgroup scm-promptexpr-access-methods **/
        ///@{

        const DUniqueString * name() const noexcept;
        obj<AExpression> body() const noexcept;

        /** handler clause for a perform to this prompt; a DLambdaExpr of
         *  (v, k).  Empty when the prompt has no `on` clause
         **/
        obj<AExpression> on_expr() const noexcept;
        /** clause run when the body completes normally; a DLambdaExpr of (x).
         *  Empty when the prompt has no `on return` clause
         **/
        obj<AExpression> on_return_expr() const noexcept;

        /** assign the `on` clause.  Separate from the ctor because the parser
         *  reaches the clauses before the body
         **/
        void assign_on_expr(obj<AExpression> x) noexcept;
        /** assign the `on return` clause.  See @ref assign_on_expr **/
        void assign_on_return_expr(obj<AExpression> x) noexcept;

        ///@}
        /** @defgroup scm-promptexpr-expression-facet **/
        ///@{

        exprtype extype() const noexcept;
        TypeRef typeref() const noexcept;
        TypeDescr valuetype() const noexcept;
        void assign_valuetype(TypeDescr td) noexcept;

        ///@}
        /** @defgroup scm-promptexpr-printable-facet **/
        ///@{

        /** structured pretty-printing: render this prompt into @p sink **/
        void pretty(xo::pp::PpSink & sink) const;

        ///@}
        /** @defgroup scm-promptexpr-gcobject-facet **/
        ///@{

        DPromptExpr * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
        void visit_gco_children(VisitReason reason,
                                obj<AGCObjectVisitor> gc) noexcept;

        ///@}

    private:
        /** expression value always has type consistent with this description **/
        TypeRef typeref_;

        /** prompt name **/
        const DUniqueString * prompt_name_ = nullptr;

        /** @ref body_ unfolds a continuation as it excutes.
         *  That continuation splits into a prefix/suffix,
         *  separated at this prompt, in this split suffix
         *  is a delimited continuation.
         **/
        obj<AExpression> body_;

        /** handler for a perform to this prompt: lambda (v, k).  May be empty **/
        obj<AExpression> on_expr_;

        /** handler for normal completion of @ref body_: lambda (x).
         *  May be empty.  Its result becomes the prompt's value
         **/
        obj<AExpression> on_return_expr_;
    };

} /*namespace xo::scm*/

/* end DPromptExpr.hpp */
