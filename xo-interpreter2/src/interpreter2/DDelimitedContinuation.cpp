/** @file DDelimitedContinuation.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "DelimitedContinuation.hpp"
#include "Closure.hpp"
#include "VsmPromptContFrame.hpp"
#include <xo/ppsink/pretty_struct.hpp>  /* sink.pretty_struct(..), field(..) */

namespace xo::scm {

    DDelimitedContinuation::DDelimitedContinuation(const DUniqueString * prompt_name,
                                                   obj<AGCObject> template_stack,
                                                   DVsmPromptContFrame * template_prompt_stack,
                                                   VsmInstr resume_pc,
                                                   VsmInstr resume_cont,
                                                   std::uint32_t n_frame,
                                                   DClosure * on_closure,
                                                   DClosure * on_return_closure)
        : prompt_name_{prompt_name},
          template_stack_{template_stack},
          template_prompt_stack_{template_prompt_stack},
          resume_pc_{resume_pc},
          resume_cont_{resume_cont},
          n_frame_{n_frame},
          on_closure_{on_closure},
          on_return_closure_{on_return_closure}
    {}

    DDelimitedContinuation *
    DDelimitedContinuation::make(obj<AAllocator> mm,
                                 const DUniqueString * prompt_name,
                                 obj<AGCObject> template_stack,
                                 DVsmPromptContFrame * template_prompt_stack,
                                 VsmInstr resume_pc,
                                 VsmInstr resume_cont,
                                 std::uint32_t n_frame,
                                 DClosure * on_closure,
                                 DClosure * on_return_closure)
    {
        void * mem = mm.alloc_for<DDelimitedContinuation>();

        return new (mem) DDelimitedContinuation(prompt_name,
                                                template_stack,
                                                template_prompt_stack,
                                                resume_pc,
                                                resume_cont,
                                                n_frame,
                                                on_closure,
                                                on_return_closure);
    }

    // gcobject facet

    DDelimitedContinuation *
    DDelimitedContinuation::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
    {
        return gc.std_move_for<DDelimitedContinuation>(this);
    }

    void
    DDelimitedContinuation::visit_gco_children(VisitReason reason,
                                               obj<AGCObjectVisitor> gc) noexcept
    {
        gc.visit_child(reason, &prompt_name_);
        gc.visit_child(reason, &template_stack_);
        gc.visit_child(reason, &template_prompt_stack_);
        gc.visit_child(reason, &on_closure_);
        gc.visit_child(reason, &on_return_closure_);
    }

    // printable facet

    void
    DDelimitedContinuation::pretty(xo::pp::PpSink & sink) const
    {
        /* the NAME renders as text, not as the DUniqueString pointer -- see
         * DPromptExpr::pretty(), where passing the pointer to field() printed
         * a raw address
         */
        const auto name = (prompt_name_
                           ? std::string_view(*prompt_name_)
                           : std::string_view(""));
        const auto qname = xo::pp::quot(name);

        /** Omitting template here because it may be deep.
         *
         *  May revisit given PpSink has (or will have) tools for
         *  pruning printed object graphs.
         **/

        sink.pretty_struct("DDelimitedContinuation",
                           xo::pp::field("prompt", qname),
                           xo::pp::field("n_frame", n_frame_),
                           xo::pp::field("resume_pc", resume_pc_));
    }

} /*namespace xo::scm*/

/* end DDelimitedContinuation.cpp */
