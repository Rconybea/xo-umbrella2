/** @file RVsmFrame.hpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/VsmFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/VsmFrame.json5]
 **/

#pragma once

#include "AVsmFrame.hpp"

namespace xo {
namespace scm {

/** @class RVsmFrame
 **/
template <typename Object>
class RVsmFrame : public Object {
private:
    using O = Object;

public:
    /** @defgroup scm-vsmframe-router-type-traits **/
    ///@{
    using ObjectType = Object;
    using DataPtr = Object::DataPtr;
    using typeseq = xo::reflect::typeseq;
    using AGCObject = AVsmFrame::AGCObject;
    using AAllocator = AVsmFrame::AAllocator;
    ///@}

    /** @defgroup scm-vsmframe-router-ctors **/
    ///@{
    RVsmFrame() {}
    RVsmFrame(Object::DataPtr data) : Object{std::move(data)} {}
    RVsmFrame(const AVsmFrame * iface, void * data)
      requires std::is_same_v<typename Object::DataType, xo::facet::DVariantPlaceholder>
      : Object(iface, data) {}

    ///@}
    /** @defgroup scm-vsmframe-router-methods **/
    ///@{

    // explicit injected content

    // builtin methods
    bool _has_null_vptr() const noexcept { return O::iface()->_has_null_vptr(); }
    typeseq _typeseq() const noexcept { return O::iface()->_typeseq(); }
    void _drop() const noexcept { O::iface()->_drop(O::data()); }

    // const methods
    obj<AGCObject> parent()  const  noexcept {
        return O::iface()->parent(O::data());
    }
    obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm, obj<AGCObject> new_parent)  const {
        return O::iface()->shallow_copy_with_parent(O::data(), mm, new_parent);
    }

    // non-const methods (still const in router!)

    ///@}
    /** @defgroup scm-vsmframe-member-vars **/
    ///@{

    static bool _valid;

    ///@}
};

template <typename Object>
bool
RVsmFrame<Object>::_valid = xo::facet::valid_object_router<Object>();

} /*namespace scm*/
} /*namespace xo*/

namespace xo { namespace facet {
    template <typename Object>
    struct RoutingFor<xo::scm::AVsmFrame, Object> {
        using RoutingType = xo::scm::RVsmFrame<Object>;
    };
} }

/* end RVsmFrame.hpp */
