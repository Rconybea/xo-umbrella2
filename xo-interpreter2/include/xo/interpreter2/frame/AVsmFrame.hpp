/** @file AVsmFrame.hpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/VsmFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [abstract_facet.hpp.j2]
 *  3. idl for facet methods
 *       [idl/VsmFrame.json5]
 **/

#pragma once

// includes (via {facet_includes})
#include <xo/facet/alloc/AAllocator.hpp>
#include <xo/alloc2/GCObject.hpp>
#include <xo/facet/top/ATop.hpp>
#include <xo/facet/obj.hpp>
#include <xo/facet/facet_implementation.hpp>
#include <xo/facet/typeseq.hpp>


namespace xo {
namespace scm {

using Copaque = const void *;
using Opaque = void *;

/**
Common API for Schematika stack frames.
**/
class AVsmFrame : public xo::facet::ATop {
public:
    /** @defgroup scm-vsmframe-type-traits **/
    ///@{
    // types
    /** integer identifying a type **/
    using typeseq = xo::facet::typeseq;
    using Copaque = const void *;
    using Opaque = void *;
    /** gc-aware object **/
    using AGCObject = xo::mm::AGCObject;
    /** allocator interface **/
    using AAllocator = xo::mm::AAllocator;
    ///@}

    /** @defgroup scm-vsmframe-methods **/
    ///@{
    // const methods
    /* _has_null_vptr(), _typeseq(), _drop(): inherited from xo::facet::ATop */
    /** the frame below this one, or an empty fop at the bottom of the chain **/
    virtual obj<AGCObject> parent(Copaque data)  const  noexcept = 0;
    /** copy this frame using memory from @p mm, but use @p new_parent as the
copy's parent link. **/
    virtual obj<AGCObject> shallow_copy_with_parent(Copaque data, obj<AAllocator> mm, obj<AGCObject> new_parent)  const = 0;

    // nonconst methods
    ///@}
}; /*AVsmFrame*/

/** Implementation IVsmFrame_DRepr of AVsmFrame for state DRepr
 *  should provide a specialization:
 *
 *    template <>
 *    struct xo::facet::FacetImplementation<AVsmFrame, DRepr> {
 *        using Impltype = IVsmFrame_DRepr;
 *    };
 *
 *  then IVsmFrame_ImplType<DRepr> --> IVsmFrame_DRepr
 **/
template <typename DRepr>
using IVsmFrame_ImplType = xo::facet::FacetImplType<AVsmFrame, DRepr>;

} /*namespace scm*/
} /*namespace xo*/

/* AVsmFrame.hpp */
