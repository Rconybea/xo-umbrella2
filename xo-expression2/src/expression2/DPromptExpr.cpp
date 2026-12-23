/** @file DPromptExpr.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "PromptExpr.hpp"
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

    DPromptExpr::DPromptExpr(TypeRef prompt_tref,
                             const DUniqueString * prompt_name,
                             obj<AExpression> body_)
        : typeref_{prompt_tref},
          prompt_name_{prompt_name},
          body_{body_}
    {
    }

    obj<AExpression,DPromptExpr>
    DPromptExpr::make(obj<AAllocator> mm,
                      const DUniqueString * prompt_name,
                      obj<AExpression> body)
    {
        return obj<AExpression,DPromptExpr>
            (_make(mm, prompt_name, body));
    }

    DPromptExpr *
    DPromptExpr::_make(obj<AAllocator> mm,
                       const DUniqueString * prompt_name,
                       obj<AExpression> body)
    {
        // note: prompt_name, body may be null here.

        void * mem = mm.alloc(typeseq::id<DPromptExpr>(), sizeof(DPromptExpr));

        // just create typevar here, then rely on type checking/inference later (?)
        // if we need this, its because need to scaffold a DPromptExpr
        // instance before we know body expression, let alone return type

        auto prefix = TypeRef::prefix_type::from_chars("pr");
        TypeRef tref = TypeRef::dwim(prefix, nullptr);

        return new (mem) DPromptExpr(tref, prompt_name, body);
    }

    obj<AExpression,DPromptExpr>
    DPromptExpr::make_empty(obj<AAllocator> mm)
    {
        return obj<AExpression,DPromptExpr>
            (_make_empty(mm));
    }

    DPromptExpr *
    DPromptExpr::_make_empty(obj<AAllocator> mm)
    {
        return _make(mm, nullptr, obj<AExpression>());
    }

    const DUniqueString *
    DPromptExpr::name() const noexcept
    {
        return prompt_name_;
    }

    obj<AExpression>
    DPromptExpr::body() const noexcept
    {
        return body_;
    }

    exprtype
    DPromptExpr::extype() const noexcept
    {
        return exprtype::prompt;
    }

    TypeRef
    DPromptExpr::typeref() const noexcept
    {
        return typeref_;
    }

    TypeDescr
    DPromptExpr::valuetype() const noexcept
    {
        return typeref_.td();
    }

    void
    DPromptExpr::assign_valuetype(TypeDescr td) noexcept
    {
        typeref_.resolve(td);
    }

    DPromptExpr *
    DPromptExpr::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
    {
        return gc.std_move_for(this);
    }

    void
    DPromptExpr::visit_gco_children(VisitReason reason,
                                    obj<AGCObjectVisitor> gc) noexcept
    {
        typeref_.visit_gco_children(reason, gc);

        gc.visit_child(reason, &prompt_name_);
        gc.visit_poly_child(reason, &body_);
    }

    void
    DPromptExpr::pretty(xo::pp::PpSink & sink) const
    {
        /* named local: field() captures BY REFERENCE (pretty_struct.hpp).
         * try_variant returns an empty obj<> when body_ is absent --
         * make_empty() leaves it unset -- so this is a FIELD THAT MAY NOT
         * EXIST, not a field with an empty value.  Same shape as
         * DIfElseExpr::pretty()
         */
        auto body
            = FacetRegistry::instance().try_variant<APrintable,
                                                    AExpression>(body_);

        /* the NAME renders as text, not as the DUniqueString pointer.  Passing
         * prompt_name_ to field() directly prints a raw address -- measured --
         * which is the defect xo-interpreter2/issues/01 is about.  DVariable
         * and DTypename use this same quot(string_view) shape
         */
        const auto name = (prompt_name_
                           ? std::string_view(*prompt_name_)
                           : std::string_view(""));
        const auto qname = xo::pp::quot(name);

        sink.pretty_struct("DPromptExpr",
                           xo::pp::field("typeref", typeref_),
                           xo::pp::field("name", qname),
                           xo::pp::field("body", body, bool(body)));
    }
}

/* end DPromptExpr.cpp */
