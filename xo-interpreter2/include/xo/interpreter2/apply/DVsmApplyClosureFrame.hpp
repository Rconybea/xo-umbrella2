/** @file DVsmApplyClosureFrame.hpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#pragma once

#include "env/DLocalEnv.hpp"
#include "VsmInstr.hpp"
#include <xo/expression2/DApplyExpr.hpp>

namespace xo {
    namespace scm {

        /** Frame to preserve VSM registers:
         *   (stack_, parent_, cont_)
         *  while applying a closure.
         **/
        class DVsmApplyClosureFrame {
        public:
            using ACollector = xo::mm::ACollector;
            using AGCObject = xo::mm::AGCObject;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;

        public:
            DVsmApplyClosureFrame(obj<AGCObject> stack,
                                  VsmInstr cont,
                                  DLocalEnv * env);

            /** create instance, using memory from @p mm **/
            static DVsmApplyClosureFrame * _make(obj<AAllocator> mm,
                                                 obj<AGCObject> parent,
                                                 VsmInstr cont,
                                                 DLocalEnv * env);

            /** create instance, using memory from @p mm **/
            template <typename Facet = AGCObject>
            static obj<Facet,DVsmApplyClosureFrame> make(obj<AAllocator> mm,
                                                         obj<AGCObject> parent,
                                                         VsmInstr cont,
                                                         DLocalEnv * env) {
                return obj<Facet,DVsmApplyClosureFrame>(_make(mm, parent, cont, env));
            }

            obj<AGCObject> parent() const { return stack_; }
            VsmInstr cont() const { return cont_; }
            DLocalEnv * local_env() const { return local_env_; }

            /** gcobject facet **/
            std::size_t shallow_size() const noexcept;
            /** copy this frame from @p mm, with @p new_parent as the copy's
             *  parent link.  See AVsmFrame
             **/
            obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm,
                                                    obj<AGCObject> new_parent) const;

            DVsmApplyClosureFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
            void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;


            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

        protected:
            /** saved VSM stack_ register **/
            obj<AGCObject> stack_;
            /** saved VSM cont_ register **/
            VsmInstr cont_;
            /** saved VSM local_env_ register **/
            DLocalEnv * local_env_ = nullptr;
        };


    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmApplyClosureFrame.hpp */
