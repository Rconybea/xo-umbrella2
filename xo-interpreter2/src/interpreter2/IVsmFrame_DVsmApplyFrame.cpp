/** @file IVsmFrame_DVsmApplyFrame.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IVsmFrame_DVsmApplyFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IVsmFrame_DVsmApplyFrame.json5]
**/

#include "apply/IVsmFrame_DVsmApplyFrame.hpp"

namespace xo {
    namespace scm {
        auto
        IVsmFrame_DVsmApplyFrame::parent(const DVsmApplyFrame & self) noexcept -> obj<AGCObject>
        {
            return self.parent();
        }

        auto
        IVsmFrame_DVsmApplyFrame::shallow_copy_with_parent(const DVsmApplyFrame & self, obj<AAllocator> mm, obj<AGCObject> new_parent) -> obj<AGCObject>
        {
            return self.shallow_copy_with_parent(mm, new_parent);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IVsmFrame_DVsmApplyFrame.cpp */
