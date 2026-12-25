/** @file IVsmFrame_Xfer.hpp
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
 *
 *  variables:
 *    {facet_hpp_fname} -> VsmFrame.hpp
 *    {impl_hpp_subdir} -> frame
 *    {facet_ns1} -> xo
 *    {facet_detail_subdir} -> frame
 *    {abstract_facet_fname} -> AVsmFrame.hpp
 **/

#pragma once

#include "AVsmFrame.hpp"
#include <xo/facet/alloc/AAllocator.hpp>
#include <xo/alloc2/GCObject.hpp>

namespace xo {
namespace scm {
    /** @class IVsmFrame_Xfer
     **/
    template <typename DRepr, typename IVsmFrame_DRepr>
    class IVsmFrame_Xfer : public AVsmFrame {
    public:
        /** @defgroup scm-vsmframe-xfer-type-traits **/
        ///@{
        /** actual implementation (not generated; often delegates to DRepr) **/
        using Impl = IVsmFrame_DRepr;
        /** integer identifying a type **/
        using typeseq = AVsmFrame::typeseq;
        using AGCObject = AVsmFrame::AGCObject;
        using AAllocator = AVsmFrame::AAllocator;
        ///@}

        /** @defgroup scm-vsmframe-xfer-methods **/
        ///@{

        static const DRepr & _dcast(Copaque d) { return *(const DRepr *)d; }
        static DRepr & _dcast(Opaque d) { return *(DRepr *)d; }

        // from AVsmFrame

        // builtin methods
        typeseq _typeseq() const noexcept override { return s_typeseq; }
        void _drop(Opaque d) const noexcept override { _dcast(d).~DRepr(); }

        // const methods
        obj<AGCObject> parent(Copaque data)  const  noexcept override {
            return I::parent(_dcast(data));
        }
        obj<AGCObject> shallow_copy_with_parent(Copaque data, obj<AAllocator> mm, obj<AGCObject> new_parent)  const override {
            return I::shallow_copy_with_parent(_dcast(data), mm, new_parent);
        }

        // non-const methods

        ///@}

    private:
        using I = Impl;

    public:
        /** @defgroup scm-vsmframe-xfer-member-vars **/
        ///@{

        /** typeseq for template parameter DRepr **/
        static typeseq s_typeseq;
        /** true iff satisfies facet implementation **/
        static bool _valid;

        ///@}
    };

    template <typename DRepr, typename IVsmFrame_DRepr>
    xo::facet::typeseq
    IVsmFrame_Xfer<DRepr, IVsmFrame_DRepr>::s_typeseq
      = xo::facet::typeseq::id<DRepr>();

    template <typename DRepr, typename IVsmFrame_DRepr>
    bool
    IVsmFrame_Xfer<DRepr, IVsmFrame_DRepr>::_valid
      = xo::facet::valid_facet_implementation<AVsmFrame,
                                              IVsmFrame_Xfer>();

} /*namespace scm */
} /*namespace xo*/

/* end IVsmFrame_Xfer.hpp */
