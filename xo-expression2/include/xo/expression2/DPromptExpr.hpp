/** @file DPromptExpr.hpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#pragma once

#include "Expression.hpp"
#include "DUniqueString.hpp"
#include <xo/stringtable2/DUniqueString.hpp>
#include <xo/alloc2/GCObjectVisitor.hpp>

namespace xo::scm {

    /** @class DPromptExpr
     *  @brief Names the endpoint of a delimited continuation
     *
     *  A PromptExpr marks the named endpoint of a delimited continuation.
     *  A matching ShiftExpr marks the beginning of that continuation,
     *  see ShiftExpr
     **/
    class DPromptExpr {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using AAllocator = xo::mm::AAllocator;

    public:
        /** @defgroup scm-promptexpr-constructors **/
        ///@{

        /** create instance: prompt-expr using memory from @p mm
         *  named @p prompt_name during execution of @p body_expr
         **/
        static DPromptExpr * make(obj<AAllocator> mm,
                                  const DUniqueString * prompt_name,
                                  obj<AExpression> body_expr);
        /** create empty skeleton.  May rely on this for parsing **/
        static DPromptExpr * make_empty(obj<AAllocator> mm);

        DPromptExpr(DUniqueString * prompt_name,
                    obj<AExpression> body);

        ///@}
        /** @defgroup scm-promptexpr-access-methods **/
        ///@{

        const DUniqueString * name() const noexcept;
        obj<AExpression> body() const noexcept { return body_; }

        ///@}

    private:
        /** prompt name **/
        const DUniqueString * prompt_name_ = nullptr;

        /** @ref body_ unfolds a continuation as it excutes.
         *  That continuation splits into a prefix, and suffix,
         *  separated at this prompt.
         **/
        obj<AExpression> body_;
    };

} /*namespace xo::scm*/

/* end DPromptExpr.hpp */
