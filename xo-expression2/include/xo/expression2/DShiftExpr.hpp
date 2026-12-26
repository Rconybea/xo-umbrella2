/** @file DShiftExpr.hpp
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

    /** @class DShiftExpr
     *  @brief Captures the delimited continuation ending at a named prompt
     *
     *  A ShiftExpr marks the beginning of a delimited continuation; the
     *  matching PromptExpr marks its endpoint, see PromptExpr.
     *
     *  Note the name here REFERS to a delimiter, where @ref DPromptExpr's
     *  name BINDS one: evaluating a shift looks @ref name() up on the vsm
     *  prompt stack.  A shift whose name is not found there is a runtime
     *  error, not a parse error -- the prompt it needs may be established by
     *  a caller.
     **/
    class DShiftExpr {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using VisitReason = xo::mm::VisitReason;
        using AAllocator = xo::mm::AAllocator;
        using TypeDescr = xo::reflect::TypeDescr;

    public:
        /** @defgroup scm-shiftexpr-constructors **/
        ///@{

        DShiftExpr(TypeRef shift_tref,
                   const DUniqueString * prompt_name);

        /** create shift expression using memory from @p mm.
         *  @p prompt_name can be nullptr
         **/
        static obj<AExpression,DShiftExpr> make(obj<AAllocator> mm,
                                                const DUniqueString * prompt_name);

        /** create instance, using memory from @p mm **/
        static DShiftExpr * _make(obj<AAllocator> mm,
                                  const DUniqueString * prompt_name);

        /** create empty skeleton.  May rely on this for parsing **/
        static obj<AExpression,DShiftExpr> make_empty(obj<AAllocator> mm);

        /** create empty skeleton.  May rely on this for parsing **/
        static DShiftExpr * _make_empty(obj<AAllocator> mm);

        ///@}
        /** @defgroup scm-shiftexpr-access-methods **/
        ///@{

        /** name of the prompt delimiting the continuation to capture **/
        const DUniqueString * name() const noexcept;

        ///@}
        /** @defgroup scm-shiftexpr-expression-facet **/
        ///@{

        exprtype extype() const noexcept;
        TypeRef typeref() const noexcept;
        TypeDescr valuetype() const noexcept;
        void assign_valuetype(TypeDescr td) noexcept;

        ///@}
        /** @defgroup scm-shiftexpr-printable-facet **/
        ///@{

        /** structured pretty-printing: render this shift into @p sink **/
        void pretty(xo::pp::PpSink & sink) const;

        ///@}
        /** @defgroup scm-shiftexpr-gcobject-facet **/
        ///@{

        DShiftExpr * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
        void visit_gco_children(VisitReason reason,
                                obj<AGCObjectVisitor> gc) noexcept;

        ///@}

    private:
        /** expression value always has type consistent with this description.
         *
         *  The value is whatever the captured continuation is resumed with,
         *  so it is not known from the shift expression alone
         **/
        TypeRef typeref_;

        /** name of the prompt this shift cuts at **/
        const DUniqueString * prompt_name_ = nullptr;
    };

} /*namespace xo::scm*/

/* end DShiftExpr.hpp */
