/** @file DPerformExpr.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "PerformExpr.hpp"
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

    DPerformExpr::DPerformExpr(TypeRef perform_tref,
                               const DUniqueString * prompt_name,
                               obj<AExpression> value_expr)
        : typeref_{perform_tref},
          prompt_name_{prompt_name},
          value_expr_{value_expr}
    {
    }

    obj<AExpression,DPerformExpr>
    DPerformExpr::make(obj<AAllocator> mm,
                       const DUniqueString * prompt_name,
                       obj<AExpression> value_expr)
    {
        return obj<AExpression,DPerformExpr>
            (_make(mm, prompt_name, value_expr));
    }

    DPerformExpr *
    DPerformExpr::_make(obj<AAllocator> mm,
                        const DUniqueString * prompt_name,
                        obj<AExpression> value_expr)
    {
        // note: prompt_name may be null here.

        void * mem = mm.alloc(typeseq::id<DPerformExpr>(), sizeof(DPerformExpr));

        /* the value of a perform is whatever its continuation is resumed with,
         * so there is nothing to resolve here; leave a typevar for type
         * checking/inference later.  Same shape as DPromptExpr::_make
         */
        auto prefix = TypeRef::prefix_type::from_chars("pf");
        TypeRef tref = TypeRef::dwim(prefix, nullptr);

        return new (mem) DPerformExpr(tref, prompt_name, value_expr);
    }

    obj<AExpression,DPerformExpr>
    DPerformExpr::make_empty(obj<AAllocator> mm)
    {
        return obj<AExpression,DPerformExpr>
            (_make_empty(mm));
    }

    DPerformExpr *
    DPerformExpr::_make_empty(obj<AAllocator> mm)
    {
        return _make(mm, nullptr, obj<AExpression>());
    }

    const DUniqueString *
    DPerformExpr::name() const noexcept
    {
        return prompt_name_;
    }

    obj<AExpression>
    DPerformExpr::value_expr() const noexcept
    {
        return value_expr_;
    }

    void
    DPerformExpr::assign_value_expr(obj<AExpression> x) noexcept
    {
        this->value_expr_ = x;
    }

    exprtype
    DPerformExpr::extype() const noexcept
    {
        return exprtype::perform;
    }

    TypeRef
    DPerformExpr::typeref() const noexcept
    {
        return typeref_;
    }

    TypeDescr
    DPerformExpr::valuetype() const noexcept
    {
        return typeref_.td();
    }

    void
    DPerformExpr::assign_valuetype(TypeDescr td) noexcept
    {
        typeref_.resolve(td);
    }

    DPerformExpr *
    DPerformExpr::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
    {
        return gc.std_move_for(this);
    }

    void
    DPerformExpr::visit_gco_children(VisitReason reason,
                                   obj<AGCObjectVisitor> gc) noexcept
    {
        typeref_.visit_gco_children(reason, gc);

        gc.visit_child(reason, &prompt_name_);
        gc.visit_poly_child(reason, &value_expr_);
    }

    void
    DPerformExpr::pretty(xo::pp::PpSink & sink) const
    {
        /* named local: field() performs BY REFERENCE (pretty_struct.hpp).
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

        /* the value may be absent -- make_empty leaves it so -- hence a
         * FIELD THAT MAY NOT EXIST, the shape DPromptExpr::pretty uses
         */
        auto value_pr
            = FacetRegistry::instance().try_variant<APrintable,
                                                    AExpression>(value_expr_);

        sink.pretty_struct("DPerformExpr",
                           xo::pp::field("typeref", typeref_),
                           xo::pp::field("name", qname),
                           xo::pp::field("value", value_pr, bool(value_pr)));
    }
}

/* end DPerformExpr.cpp */
