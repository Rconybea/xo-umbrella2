/** @file DVsmApplyFrame.hpp
 *
 *  @author Roland Conybeare, Feb 2026
 **/

#pragma once

#include "VsmInstr.hpp"
#include <xo/procedure2/Procedure.hpp>
#include <xo/object2/DArray.hpp>

namespace xo {
    namespace scm {
        class DVsmApplyFrame {
        public:
            using AProcedure = xo::scm::AProcedure;
            using AGCObject = xo::mm::AGCObject;
            using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
            using VisitReason = xo::mm::VisitReason;
            using AAllocator = xo::mm::AAllocator;

        public:
            DVsmApplyFrame(obj<AGCObject> old_parent,
                           VsmInstr old_cont,
                           DArray * args);

            /** create instance using memory from @p mm **/
            static DVsmApplyFrame * _make(obj<AAllocator> mm,
                                          obj<AGCObject> old_parent,
                                          VsmInstr old_cont,
                                          DArray * args);

            /** create instance using memory from @p mm **/
            template <typename Facet = AGCObject>
            static obj<Facet,DVsmApplyFrame> make(obj<AAllocator> mm,
                                                  obj<AGCObject> old_parent,
                                                  VsmInstr old_cont,
                                                  DArray * args) {
                return obj<Facet,DVsmApplyFrame>(_make(mm, old_parent, old_cont, args));
            }

            obj<AGCObject> parent() const noexcept { return parent_; }
            VsmInstr cont() const noexcept { return cont_; }
            obj<AGCObject> fn() const noexcept { return fn_; }
            DArray * args() const noexcept { return args_; }

            void assign_fn(obj<AGCObject> x) { this->fn_ = x; }

            /** copy this frame from @p mm, with @p new_parent as the copy's
             *  parent link.  See AVsmFrame
             **/
            obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm,
                                                    obj<AGCObject> new_parent) const;

            DVsmApplyFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
            void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;


            /** structured pretty-printing: render into @p sink **/
            void pretty(xo::pp::PpSink & sink) const;

        private:
            /** saved VSM stack; restore when this frame consumed **/
            obj<AGCObject> parent_;
            /** saved continuation; restore when this frame consumed **/
            VsmInstr cont_;
            /** evaluated target procedure.
             *
             *  note: when initially created, this will be unpopulated;
             *        don't know correct value until we evaluate
             *        expression in head position.
             *
             *  Must exhibit either:
             *  1. AProcedure    facet (runs natively)
             *  2. AVsmProcedure facet (requires schematika runtime)
             **/
            obj<AGCObject> fn_;
            /** evaluated arguments (to target procedure) **/
            DArray * args_;
        };
    } /*namespace scm*/
} /*namespace xo*/

/* end DVsmApplyFrame.hpp */
