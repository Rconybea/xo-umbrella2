/** @file DCaptureExpr.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "CaptureExpr.hpp"
#include "exprtype.hpp"
#include <xo/stringtable2/UniqueString.hpp>
#include <xo/printable2/Printable.hpp>
#include <xo/facet/FacetRegistry.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo::scm {
    using xo::print::APrintable;
    using xo::facet::FacetRegistry;
    using xo::reflect::TypeDescr;
    using xo::reflect::typeseq;

    DCaptureExpr::DCaptureExpr(TypeRef capture_tref,
                           const DUniqueString * prompt_name)
        : typeref_{capture_tref},
          prompt_name_{prompt_name}
    {
    }

    obj<AExpression,DCaptureExpr>
    DCaptureExpr::make(obj<AAllocator> mm,
                     const DUniqueString * prompt_name)
    {
        return obj<AExpression,DCaptureExpr>
            (_make(mm, prompt_name));
    }

    DCaptureExpr *
    DCaptureExpr::_make(obj<AAllocator> mm,
                      const DUniqueString * prompt_name)
    {
        // note: prompt_name may be null here.

        void * mem = mm.alloc(typeseq::id<DCaptureExpr>(), sizeof(DCaptureExpr));

        /* the value of a capture is whatever its continuation is resumed with,
         * so there is nothing to resolve here; leave a typevar for type
         * checking/inference later.  Same shape as DPromptExpr::_make
         */
        auto prefix = TypeRef::prefix_type::from_chars("sh");
        TypeRef tref = TypeRef::dwim(prefix, nullptr);

        return new (mem) DCaptureExpr(tref, prompt_name);
    }

    obj<AExpression,DCaptureExpr>
    DCaptureExpr::make_empty(obj<AAllocator> mm)
    {
        return obj<AExpression,DCaptureExpr>
            (_make_empty(mm));
    }

    DCaptureExpr *
    DCaptureExpr::_make_empty(obj<AAllocator> mm)
    {
        return _make(mm, nullptr);
    }

    const DUniqueString *
    DCaptureExpr::name() const noexcept
    {
        return prompt_name_;
    }

    exprtype
    DCaptureExpr::extype() const noexcept
    {
        return exprtype::capture;
    }

    TypeRef
    DCaptureExpr::typeref() const noexcept
    {
        return typeref_;
    }

    TypeDescr
    DCaptureExpr::valuetype() const noexcept
    {
        return typeref_.td();
    }

    void
    DCaptureExpr::assign_valuetype(TypeDescr td) noexcept
    {
        typeref_.resolve(td);
    }

    DCaptureExpr *
    DCaptureExpr::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
    {
        return gc.std_move_for(this);
    }

    void
    DCaptureExpr::visit_gco_children(VisitReason reason,
                                   obj<AGCObjectVisitor> gc) noexcept
    {
        typeref_.visit_gco_children(reason, gc);

        gc.visit_child(reason, &prompt_name_);
    }

    void
    DCaptureExpr::pretty(xo::pp::PpSink & sink) const
    {
        /* named local: field() captures BY REFERENCE (pretty_struct.hpp).
         *
         * the NAME renders as text, not as the DUniqueString pointer.
         * Passing prompt_name_ to field() directly prints a raw address --
         * measured, see xo-interpreter2/issues/01.  DPromptExpr, DVariable
         * and DTypename use this same quot(string_view) shape
         */
        const auto name = (prompt_name_
                           ? std::string_view(*prompt_name_)
                           : std::string_view(""));
        const auto qname = xo::pp::quot(name);

        sink.pretty_struct("DCaptureExpr",
                           xo::pp::field("typeref", typeref_),
                           xo::pp::field("name", qname));
    }
}

/* end DCaptureExpr.cpp */
