/** @file DCaptureExpr.hpp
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

    /** @class DCaptureExpr
     *  @brief Captures the delimited continuation ending at a named prompt
     *
     *  A CaptureExpr marks the beginning of a delimited continuation; the
     *  matching PromptExpr marks its endpoint, see PromptExpr.
     *
     *  Note the name here REFERS to a delimiter, where @ref DPromptExpr's
     *  name BINDS one: evaluating a capture looks @ref name() up on the vsm
     *  prompt stack.  A capture whose name is not found there is a runtime
     *  error, not a parse error -- the prompt it needs may be established by
     *  a caller.
     **/
    class DCaptureExpr {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using VisitReason = xo::mm::VisitReason;
        using AAllocator = xo::mm::AAllocator;
        using TypeDescr = xo::reflect::TypeDescr;

    public:
        /** @defgroup scm-captureexpr-constructors **/
        ///@{

        DCaptureExpr(TypeRef capture_tref,
                   const DUniqueString * prompt_name);

        /** create capture expression using memory from @p mm.
         *  @p prompt_name can be nullptr
         **/
        static obj<AExpression,DCaptureExpr> make(obj<AAllocator> mm,
                                                const DUniqueString * prompt_name);

        /** create instance, using memory from @p mm **/
        static DCaptureExpr * _make(obj<AAllocator> mm,
                                  const DUniqueString * prompt_name);

        /** create empty skeleton.  May rely on this for parsing **/
        static obj<AExpression,DCaptureExpr> make_empty(obj<AAllocator> mm);

        /** create empty skeleton.  May rely on this for parsing **/
        static DCaptureExpr * _make_empty(obj<AAllocator> mm);

        ///@}
        /** @defgroup scm-captureexpr-access-methods **/
        ///@{

        /** name of the prompt delimiting the continuation to capture **/
        const DUniqueString * name() const noexcept;

        ///@}
        /** @defgroup scm-captureexpr-expression-facet **/
        ///@{

        exprtype extype() const noexcept;
        TypeRef typeref() const noexcept;
        TypeDescr valuetype() const noexcept;
        void assign_valuetype(TypeDescr td) noexcept;

        ///@}
        /** @defgroup scm-captureexpr-printable-facet **/
        ///@{

        /** structured pretty-printing: render this capture into @p sink **/
        void pretty(xo::pp::PpSink & sink) const;

        ///@}
        /** @defgroup scm-captureexpr-gcobject-facet **/
        ///@{

        DCaptureExpr * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
        void visit_gco_children(VisitReason reason,
                                obj<AGCObjectVisitor> gc) noexcept;

        ///@}

    private:
        /** expression value always has type consistent with this description.
         *
         *  The value is whatever the captured continuation is resumed with,
         *  so it is not known from the capture expression alone
         **/
        TypeRef typeref_;

        /** name of the prompt this capture cuts at **/
        const DUniqueString * prompt_name_ = nullptr;
    };

} /*namespace xo::scm*/

/* end DCaptureExpr.hpp */
