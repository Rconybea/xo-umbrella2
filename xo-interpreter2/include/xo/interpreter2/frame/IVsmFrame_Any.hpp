/** @file IVsmFrame_Any.hpp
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
#include <xo/facet/obj.hpp>

namespace xo { namespace scm { class IVsmFrame_Any; } }

namespace xo {
namespace facet {

template <>
struct FacetImplementation<xo::scm::AVsmFrame,
                           DVariantPlaceholder>
{
    using ImplType = xo::scm::IVsmFrame_Any;
};

}
}

namespace xo {
namespace scm {

    /** @class IVsmFrame_Any
     *  @brief AVsmFrame implementation for empty variant instance
     **/
    class IVsmFrame_Any : public AVsmFrame {
    public:
        /** @defgroup scm-vsmframe-any-type-traits **/
        ///@{

        /** integer identifying a type **/
        using typeseq = xo::facet::typeseq;
        using AGCObject = AVsmFrame::AGCObject;
        using AAllocator = AVsmFrame::AAllocator;

        ///@}
        /** @defgroup scm-vsmframe-any-methods **/
        ///@{

        const AVsmFrame * iface() const { return std::launder(this); }

        // from AVsmFrame

        // builtin methods
        typeseq _typeseq() const noexcept override { return s_typeseq; }
        [[noreturn]] void _drop(Opaque) const noexcept override { _fatal(); }

        // const methods
        [[noreturn]] obj<AGCObject> parent(Copaque)  const  noexcept override { _fatal(); }
        [[noreturn]] obj<AGCObject> shallow_copy_with_parent(Copaque, obj<AAllocator>, obj<AGCObject>)  const override { _fatal(); }

        // nonconst methods

        ///@}

    private:
        /** @defgraoup scm-vsmframe-any-private-methods **/
        ///@{

        [[noreturn]] static void _fatal();

        ///@}

    public:
        /** @defgroup scm-vsmframe-any-member-vars **/
        ///@{

        static typeseq s_typeseq;
        static bool _valid;

        ///@}
    };

} /*namespace scm */
} /*namespace xo */

/* IVsmFrame_Any.hpp */
