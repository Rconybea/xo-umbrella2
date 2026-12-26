/** @file DVsmApplyFrame.cpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#include "VsmApplyFrame.hpp"
#include <xo/object2/Array.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo {
    using xo::pp::field;
    using xo::mm::AGCObject;
    using xo::facet::typeseq;

    namespace scm {

        DVsmApplyFrame::DVsmApplyFrame(obj<AGCObject> old_parent,
                                       VsmInstr old_cont,
                                       DArray * args)
            : parent_{old_parent},
              cont_{old_cont},
              args_{args}
        {}

        DVsmApplyFrame *
        DVsmApplyFrame::_make(obj<AAllocator> mm,
                             obj<AGCObject> old_parent,
                             VsmInstr old_cont,
                             DArray * args)
        {
            DVsmApplyFrame * result = nullptr;

            void * mem = mm.alloc(typeseq::id<DVsmApplyFrame>(),
                                  sizeof(DVsmApplyFrame));

            result = new (mem) DVsmApplyFrame(old_parent,
                                              old_cont,
                                              args);

            assert(result);

            return result;
        }

        obj<AGCObject>
        DVsmApplyFrame::shallow_copy_with_parent(obj<AAllocator> mm,
                                                 obj<AGCObject> new_parent) const
        {
            /* args_ is this frame's own ACCUMULATOR, not a shared referent:
             * _do_evalargs_op push_back()s each evaluated argument into it.
             * So the copy needs its own, or two resumptions of one captured
             * continuation write into the same array -- MEASURED: with the
             * array shared, `on (v, k) { k(1) + k(2); }` over
             * `1 + perform h 0` gives 4 rather than 5, because by the second
             * resumption the array is already at capacity and push_back fails
             * silently, re-applying the first resumption's arguments
             */
            DArray * args_copy = DArray::copy(mm, args_, args_->capacity());

            if (!args_copy) {
                assert(false);

                /* in any case, we can't make progress */
                return obj<AGCObject>();
            }

            /* fn_ is not a ctor argument -- it is assigned once the callee is
             * known, so the copy has to carry it separately
             */
            auto copy = DVsmApplyFrame::make(mm, new_parent, cont_, args_copy);

            copy->assign_fn(fn_);

            return copy;
        }

        DVsmApplyFrame *
        DVsmApplyFrame::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
        {
            return gc.std_move_for(this);
        }

        void
        DVsmApplyFrame::visit_gco_children(VisitReason reason,
                                           obj<AGCObjectVisitor> gc) noexcept
        {
            gc.visit_child(reason, &parent_);
            gc.visit_child(reason, &fn_);
            gc.visit_child(reason, &args_);
        }

        void
        DVsmApplyFrame::pretty(xo::pp::PpSink & sink) const
        {
            /* named local: field() captures BY REFERENCE and size() returns
             * by value.
             *
             * args_ dereferenced unguarded, exactly as legacy does.  Whether
             * it can be null here is UNVERIFIED -- recorded in
             * .xo-backlog/xo-reader2/issues/01-ssm-printer-null-children.md
             * alongside DLocalEnv, which has the identical shape and where
             * the factory demonstrably does not check.
             */
            const auto n_args = args_->size();

            sink.pretty_struct("DVsmApplyFrame",
                               field("cont", cont_),
                               field("n_args", n_args));
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmApplyFrame.cpp */
