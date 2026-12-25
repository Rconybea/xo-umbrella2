/** @file IVsmFrame_DVsmApplyClosureFrame.hpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IVsmFrame_DVsmApplyClosureFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_repr.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IVsmFrame_DVsmApplyClosureFrame.json5]
 **/

#pragma once

#include "VsmFrame.hpp"
#include "VsmFrame.hpp"
#include "frame/IVsmFrame_Xfer.hpp"
#include "DVsmApplyClosureFrame.hpp"

namespace xo { namespace scm { class IVsmFrame_DVsmApplyClosureFrame; } }

namespace xo {
    namespace facet {
        template <>
        struct FacetImplementation<xo::scm::AVsmFrame,
                                   xo::scm::DVsmApplyClosureFrame>
        {
            using ImplType = xo::scm::IVsmFrame_Xfer
              <xo::scm::DVsmApplyClosureFrame,
               xo::scm::IVsmFrame_DVsmApplyClosureFrame>;
        };
    }
}

namespace xo {
    namespace scm {
        /** @class IVsmFrame_DVsmApplyClosureFrame
         **/
        class IVsmFrame_DVsmApplyClosureFrame {
        public:
            /** @defgroup scm-vsmframe-dvsmapplyclosureframe-type-traits **/
            ///@{
            using AGCObject = xo::scm::AVsmFrame::AGCObject;
            using AAllocator = xo::scm::AVsmFrame::AAllocator;
            using Copaque = xo::scm::AVsmFrame::Copaque;
            using Opaque = xo::scm::AVsmFrame::Opaque;
            ///@}
            /** @defgroup scm-vsmframe-dvsmapplyclosureframe-methods **/
            ///@{
            // const methods
            /** the frame below this one, or an empty fop at the bottom of the chain **/
            static obj<AGCObject> parent(const DVsmApplyClosureFrame & self) noexcept;
            /** copy this frame using memory from @p mm, but use @p new_parent as the
copy's parent link. **/
            static obj<AGCObject> shallow_copy_with_parent(const DVsmApplyClosureFrame & self, obj<AAllocator> mm, obj<AGCObject> new_parent);

            // non-const methods
            ///@}
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end */