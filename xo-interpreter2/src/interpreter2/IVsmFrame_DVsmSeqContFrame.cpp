/** @file IVsmFrame_DVsmSeqContFrame.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IVsmFrame_DVsmSeqContFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IVsmFrame_DVsmSeqContFrame.json5]
**/

#include "sequence/IVsmFrame_DVsmSeqContFrame.hpp"

namespace xo {
    namespace scm {
        auto
        IVsmFrame_DVsmSeqContFrame::parent(const DVsmSeqContFrame & self) noexcept -> obj<AGCObject>
        {
            return self.parent();
        }

        auto
        IVsmFrame_DVsmSeqContFrame::shallow_copy_with_parent(const DVsmSeqContFrame & self, obj<AAllocator> mm, obj<AGCObject> new_parent) -> obj<AGCObject>
        {
            return self.shallow_copy_with_parent(mm, new_parent);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IVsmFrame_DVsmSeqContFrame.cpp */
