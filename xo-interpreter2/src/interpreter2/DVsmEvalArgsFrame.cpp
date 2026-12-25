/** @file DVsmEvalArgsFrame.cpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#include "VsmEvalArgsFrame.hpp"
#include "VsmApplyFrame.hpp"
#include <xo/expression2/ApplyExpr.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::mm::AGCObject;
    using xo::facet::typeseq;

    namespace scm {

        // ----- VsmEvalArgsFrame -----

        DVsmEvalArgsFrame::DVsmEvalArgsFrame(DVsmApplyFrame * parent_apply,
                                             VsmInstr cont,
                                             DApplyExpr * apply_expr,
                                             int32_t i_arg)
        : parent_apply_{parent_apply},
          cont_{cont},
          apply_expr_{apply_expr},
          i_arg_{i_arg}
        {}

        DVsmEvalArgsFrame *
        DVsmEvalArgsFrame::_make(obj<AAllocator> mm,
                                 DVsmApplyFrame * apply_frame,
                                 VsmInstr cont,
                                 DApplyExpr * apply_expr,
                                 int32_t i_arg)
        {
            DVsmEvalArgsFrame * result = nullptr;

            void * mem = mm.alloc(typeseq::id<DVsmEvalArgsFrame>(),
                                  sizeof(DVsmEvalArgsFrame));

            result = new (mem) DVsmEvalArgsFrame(apply_frame, cont, apply_expr, i_arg);

            assert(result);

            return result;
        }

        obj<AGCObject>
        DVsmEvalArgsFrame::parent() const noexcept
        {
            return obj<AGCObject,DVsmApplyFrame>(parent_apply_);
        }

        obj<AGCObject>
        DVsmEvalArgsFrame::shallow_copy_with_parent(obj<AAllocator> mm,
                                                    obj<AGCObject> new_parent) const
        {
            auto parent_apply = obj<AGCObject,DVsmApplyFrame>::from(new_parent);

            assert(parent_apply);

            return DVsmEvalArgsFrame::make(mm, parent_apply.data(), cont_,
                                           const_cast<DApplyExpr *>(apply_expr_),
                                           i_arg_);
        }

        DVsmEvalArgsFrame *
        DVsmEvalArgsFrame::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
        {
            return gc.std_move_for(this);
        }

        void
        DVsmEvalArgsFrame::visit_gco_children(VisitReason reason,
                                              obj<AGCObjectVisitor> gc) noexcept
        {
            gc.visit_child(reason, &parent_apply_);
            gc.visit_child(reason, &apply_expr_);
        }

        void
        DVsmEvalArgsFrame::pretty(xo::pp::PpSink & sink) const
        {
            sink.pretty_struct("DVsmEvalArgsFrame",
                               field("cont", cont_),
                               field("i_arg", i_arg_));
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end VsmEvalArgsFrame.cpp */
