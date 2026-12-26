/** @file IVsmFrame_DVsmPerformContFrame.cpp
 *
 *  Generated automagically from ingredients:
 *  1. code generator:
 *       [xo-facet/codegen/genfacet]
 *     arguments:
 *       --input [idl/IVsmFrame_DVsmPerformContFrame.json5]
 *  2. jinja2 template for abstract facet .hpp file:
 *       [iface_facet_any.hpp.j2]
 *  3. idl for facet methods
 *       [idl/IVsmFrame_DVsmPerformContFrame.json5]
**/

#include "perform/IVsmFrame_DVsmPerformContFrame.hpp"

namespace xo {
    namespace scm {
        auto
        IVsmFrame_DVsmPerformContFrame::parent(const DVsmPerformContFrame & self) noexcept -> obj<AGCObject>
        {
            return self.parent();
        }

        auto
        IVsmFrame_DVsmPerformContFrame::shallow_copy_with_parent(const DVsmPerformContFrame & self, obj<AAllocator> mm, obj<AGCObject> new_parent) -> obj<AGCObject>
        {
            return self.shallow_copy_with_parent(mm, new_parent);
        }


    } /*namespace scm*/
} /*namespace xo*/

/* end IVsmFrame_DVsmPerformContFrame.cpp */
