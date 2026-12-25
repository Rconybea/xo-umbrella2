/** @file IVsmFrame_DVsmSeqContFrame.hpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IVsmFrame_DVsmSeqContFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_repr.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IVsmFrame_DVsmSeqContFrame.json5]
 **/

#pragma once

#include "VsmFrame.hpp"
#include "VsmFrame.hpp"
#include "frame/IVsmFrame_Xfer.hpp"
#include "DVsmSeqContFrame.hpp"

namespace xo { namespace scm { class IVsmFrame_DVsmSeqContFrame; } }

namespace xo {
    namespace facet {
        template <>
        struct FacetImplementation<xo::scm::AVsmFrame,
                                   xo::scm::DVsmSeqContFrame>
        {
            using ImplType = xo::scm::IVsmFrame_Xfer
              <xo::scm::DVsmSeqContFrame,
               xo::scm::IVsmFrame_DVsmSeqContFrame>;
        };
    }
}

namespace xo {
    namespace scm {
        /** @class IVsmFrame_DVsmSeqContFrame
         **/
        class IVsmFrame_DVsmSeqContFrame {
        public:
            /** @defgroup scm-vsmframe-dvsmseqcontframe-type-traits **/
            ///@{
            using AGCObject = xo::scm::AVsmFrame::AGCObject;
            using AAllocator = xo::scm::AVsmFrame::AAllocator;
            using Copaque = xo::scm::AVsmFrame::Copaque;
            using Opaque = xo::scm::AVsmFrame::Opaque;
            ///@}
            /** @defgroup scm-vsmframe-dvsmseqcontframe-methods **/
            ///@{
            // const methods
            /** the frame below this one, or an empty fop at the bottom of the chain **/
            static obj<AGCObject> parent(const DVsmSeqContFrame & self) noexcept;
            /** copy this frame using memory from @p mm, but use @p new_parent as the
copy's parent link. **/
            static obj<AGCObject> shallow_copy_with_parent(const DVsmSeqContFrame & self, obj<AAllocator> mm, obj<AGCObject> new_parent);

            // non-const methods
            ///@}
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end */