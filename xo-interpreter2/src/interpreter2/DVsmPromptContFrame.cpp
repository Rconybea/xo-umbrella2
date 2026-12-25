/** @file DVsmPromptContFrame.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "VsmPromptContFrame.hpp"
#include <xo/expression2/PromptExpr.hpp>

// #include <xo/alloc2/Collector.hpp>
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo::scm {
    using xo::mm::AGCObject;

    DVsmPromptContFrame::DVsmPromptContFrame(const DUniqueString * prompt_name,
                                             obj<AGCObject> parent_stack,
                                             DVsmPromptContFrame * parent_prompt_stack,
                                             VsmInstr cont)
        : prompt_name_{prompt_name},
          parent_stack_{parent_stack},
          parent_prompt_stack_{parent_prompt_stack},
          cont_{cont}
    {}

    DVsmPromptContFrame *
    DVsmPromptContFrame::_make(obj<AAllocator> mm,
                              const DUniqueString * prompt_name,
                              obj<AGCObject> parent_stack,
                              DVsmPromptContFrame * parent_prompt_stack,
                              VsmInstr cont)
    {
        void * mem = mm.alloc_for<DVsmPromptContFrame>();

        return new (mem) DVsmPromptContFrame(prompt_name,
                                             parent_stack, parent_prompt_stack,
                                             cont);
    }

    // gcobject facet

    obj<AGCObject>
    DVsmPromptContFrame::shallow_copy_with_parent(obj<AAllocator> mm,
                                                  obj<AGCObject> new_parent) const
    {
        return DVsmPromptContFrame::make(mm, prompt_name_, new_parent,
                                         nullptr /*parent_prompt_stack: see header*/,
                                         cont_);
    }

    DVsmPromptContFrame *
    DVsmPromptContFrame::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
    {
        return gc.std_move_for<DVsmPromptContFrame>(this);
    }

    void
    DVsmPromptContFrame::visit_gco_children(VisitReason reason,
                                            obj<AGCObjectVisitor> gc) noexcept
    {
        gc.visit_child(reason, &prompt_name_);
        gc.visit_child(reason, &parent_stack_);
        gc.visit_child(reason, &parent_prompt_stack_);
    }

    void
    DVsmPromptContFrame::pretty(xo::pp::PpSink & sink) const
    {
        /* the NAME renders as text, not as the DUniqueString pointer -- see
         * DPromptExpr::pretty(), where passing the pointer to field() printed
         * a raw address (the defect xo-interpreter2/issues/01 is about)
         */
        const auto name = (prompt_name_
                           ? std::string_view(*prompt_name_)
                           : std::string_view(""));
        const auto qname = xo::pp::quot(name);

        /* fields chosen to match DVsmSeqContFrame::pretty()'s economy: what
         * identifies this frame, and where it resumes.  parent_stack_ is
         * deliberately absent -- rendering it walks the whole stack, and
         * execute_one() prints the stack on every step
         */
        sink.pretty_struct("DVsmPromptContFrame",
                           xo::pp::field("name", qname),
                           xo::pp::field("cont", cont_));
    }

} /*namespace xo::scm*/

/* end DVsmPromptContFrame.cpp */
