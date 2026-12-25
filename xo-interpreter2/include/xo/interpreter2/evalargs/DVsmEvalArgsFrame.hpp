/** @file DVsmEvalArgsFrame.hpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#pragma once

#include "VsmApplyFrame.hpp"
#include <xo/expression2/DApplyExpr.hpp>

namespace xo {
    namespace scm {

        /** frame for executing an apply expression **/
        class DVsmEvalArgsFrame {
        public:
            using AGCObject = xo::mm::AGCObject;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;

        public:
            /** see picture in VirtualSchematikaMachine._do_eval_apply_op()
             *
             * old_parent = [apply frame]
             * old_cont   = [xfer to called function]
             *
             **/
            DVsmEvalArgsFrame(DVsmApplyFrame * parent_apply,
                              VsmInstr cont,
                              DApplyExpr * apply_expr,
                              int32_t i_arg);

            static DVsmEvalArgsFrame * _make(obj<AAllocator> mm,
                                             DVsmApplyFrame * apply_frame,
                                             VsmInstr old_cont,
                                             DApplyExpr * apply_expr,
                                             int32_t i_arg);

            /** typically want @p i_arg to be -1 for new frames **/
            template <typename Facet = AGCObject>
            static obj<Facet,DVsmEvalArgsFrame> make(obj<AAllocator> mm,
                                                     DVsmApplyFrame * apply_frame,
                                                     VsmInstr old_cont,
                                                     DApplyExpr * apply_expr,
                                                     int32_t i_arg) {
                return obj<Facet,DVsmEvalArgsFrame>(_make(mm, apply_frame, old_cont,
                                                          apply_expr, i_arg));
            }

            DVsmApplyFrame * parent_apply() const noexcept { return parent_apply_; }

            /** AVsmFrame::parent(): parent_apply_, widened **/
            obj<AGCObject> parent() const noexcept;

            /** copy this frame from @p mm, with @p new_parent as the copy's
             *  parent link.  See AVsmFrame.
             *
             *  @p new_parent must be a DVsmApplyFrame -- an evalargs frame's
             *  parent always is
             **/
            obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm,
                                                    obj<AGCObject> new_parent) const;
            VsmInstr cont() const noexcept { return cont_; }
            const DApplyExpr * apply_expr() const noexcept { return apply_expr_;  }
            int32_t i_arg() const noexcept { return i_arg_; }

            int32_t increment_arg() { return ++i_arg_; }

            DVsmEvalArgsFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
            void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;

            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

        protected:
            /** parent stack frame **/
            DVsmApplyFrame * parent_apply_ = nullptr;
            /** continuation after eval args completed (always VsmInstr::c_apply) **/
            VsmInstr cont_;

            /** expression being evaluated **/
            DApplyExpr * apply_expr_ = nullptr;

            /** next argument to be evaluated. -1 means function head **/
            int32_t i_arg_ = -1;
        };

    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmEvalArgsFrame.hpp */
