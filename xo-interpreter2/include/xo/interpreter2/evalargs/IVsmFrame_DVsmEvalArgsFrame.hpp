/** @file IVsmFrame_DVsmEvalArgsFrame.hpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IVsmFrame_DVsmEvalArgsFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_repr.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IVsmFrame_DVsmEvalArgsFrame.json5]
 **/

#pragma once

#include "VsmFrame.hpp"
#include "VsmFrame.hpp"
#include "frame/IVsmFrame_Xfer.hpp"
#include "DVsmEvalArgsFrame.hpp"

namespace xo { namespace scm { class IVsmFrame_DVsmEvalArgsFrame; } }

namespace xo {
    namespace facet {
        template <>
        struct FacetImplementation<xo::scm::AVsmFrame,
                                   xo::scm::DVsmEvalArgsFrame>
        {
            using ImplType = xo::scm::IVsmFrame_Xfer
              <xo::scm::DVsmEvalArgsFrame,
               xo::scm::IVsmFrame_DVsmEvalArgsFrame>;
        };
    }
}

namespace xo {
    namespace scm {
        /** @class IVsmFrame_DVsmEvalArgsFrame
         **/
        class IVsmFrame_DVsmEvalArgsFrame {
        public:
            /** @defgroup scm-vsmframe-dvsmevalargsframe-type-traits **/
            ///@{
            using AGCObject = xo::scm::AVsmFrame::AGCObject;
            using AAllocator = xo::scm::AVsmFrame::AAllocator;
            using Copaque = xo::scm::AVsmFrame::Copaque;
            using Opaque = xo::scm::AVsmFrame::Opaque;
            ///@}
            /** @defgroup scm-vsmframe-dvsmevalargsframe-methods **/
            ///@{
            // const methods
            /** the frame below this one, or an empty fop at the bottom of the chain **/
            static obj<AGCObject> parent(const DVsmEvalArgsFrame & self) noexcept;
            /** copy this frame using memory from @p mm, but use @p new_parent as the
copy's parent link. **/
            static obj<AGCObject> shallow_copy_with_parent(const DVsmEvalArgsFrame & self, obj<AAllocator> mm, obj<AGCObject> new_parent);

            // non-const methods
            ///@}
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end */