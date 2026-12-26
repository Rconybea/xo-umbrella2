/** @file DDelimitedContinuation.hpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#pragma once

#include "VsmInstr.hpp"
//#include "VsmPromptContFrame.hpp"
#include <xo/stringtable2/UniqueString.hpp>
#include <xo/alloc2/GCObject.hpp>

namespace xo::scm {
    class DVsmPromptContFrame;
    class DClosure;

    /** @class DDelimitedContinuation
     *  @brief a captured delimited continuation, as a first-class value
     *
     *  Represents a function of type (any -> any).
     *  Invoking the function executes the continuation up to its endpoint.
     *  Produced by evaluating a CaptureExpr.
     *
     *  Note also that after a capture returns, ordinary control continues through
     *  the original continuation at that point, and so mutates the original
     *  span of stack frames.  A delimited continuation needs to have copied these
     *  frames before the original thread of control perturbs them.
     **/
    class DDelimitedContinuation {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using VisitReason = xo::mm::VisitReason;
        using AAllocator = xo::mm::AAllocator;
        using AGCObject = xo::mm::AGCObject;

    public:
        /** @defgroup scm-delimitedcontinuation-ctors constructors **/
        ///@{

        DDelimitedContinuation(const DUniqueString * prompt_name,
                               obj<AGCObject> template_stack,
                               DVsmPromptContFrame * template_prompt_stack,
                               VsmInstr resume_pc,
                               VsmInstr resume_cont,
                               std::uint32_t n_frame,
                               DClosure * on_closure,
                               DClosure * on_return_closure);

        /** create instance using memory from @p mm.
         *
         *  @p template_stack must already be a COPY -- this constructor takes
         *  ownership of it as the template and never executes through it
         **/
        static DDelimitedContinuation * make(obj<AAllocator> mm,
                                             const DUniqueString * prompt_name,
                                             obj<AGCObject> template_stack,
                                             DVsmPromptContFrame * template_prompt_stack,
                                             VsmInstr resume_pc,
                                             VsmInstr resume_cont,
                                             std::uint32_t n_frame,
                                             DClosure * on_closure,
                                             DClosure * on_return_closure);

        ///@}
        /** @defgroup scm-delimitedcontinuation-access access methods **/
        ///@{

        /** name of the prompt this continuation is delimited by **/
        const DUniqueString * prompt_name() const noexcept { return prompt_name_; }

        /** head of the pristine template chain.  Copy before running **/
        obj<AGCObject> template_stack() const noexcept { return template_stack_; }

        /** prompt chain the template was captured under **/
        DVsmPromptContFrame * template_prompt_stack() const noexcept {
            return template_prompt_stack_;
        }

        /** pc to install when this continuation is invoked **/
        VsmInstr resume_pc() const noexcept { return resume_pc_; }

        /** cont to install when this continuation is invoked **/
        VsmInstr resume_cont() const noexcept { return resume_cont_; }

        /** number of frames in the template.  For rendering and for sizing a
         *  copy; NOT authoritative for traversal -- walk the chain for that
         **/
        std::uint32_t n_frame() const noexcept { return n_frame_; }

        /** the handler this resumption RE-INSTALLS when invoked, or null.
         *
         *  Non-null exactly when this continuation is a handler resumption --
         *  i.e. it came from a `perform`.  A `capture` stores null here, which
         *  is what keeps its continuation composable: see issues/07 and
         *  issues/10.  The presence of a handler IS the deep/shallow
         *  distinction; no separate flag is needed
         **/
        DClosure * on_closure() const noexcept { return on_closure_; }

        /** the `on return` clause re-installed alongside @ref on_closure **/
        DClosure * on_return_closure() const noexcept { return on_return_closure_; }

        ///@}
        /** @defgroup scm-delimitedcontinuation-printable-facet **/
        ///@{

        /** structured pretty-printing: render into @p sink.
         *
         *  Deliberately does NOT walk the template -- a captured continuation
         *  can be arbitrarily deep, and the machine renders its registers on
         *  every step
         **/
        void pretty(xo::pp::PpSink & sink) const;

        ///@}
        /** @defgroup scm-delimitedcontinuation-gcobject-facet **/
        ///@{

        DDelimitedContinuation * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
        void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;

        ///@}

    private:
        /** @defgroup scm-delimitedcontinuation-members member variables **/
        ///@{

        /** name for the delimiting prompt.
         *  Copied from @code DVsmPromptContFrame::prompt_name_ @endcode
         **/
        const DUniqueString * prompt_name_ = nullptr;

        /** pristine template: copied chain of vsm stack frames,
         *  spanning the delimited interval represented by this continuation.
         *
         *  Promise: frames in this stack are immutable: may modify a copy,
         *           but must preserve the original.
         *           It follows that execution can only use a copy.
         **/
        obj<AGCObject> template_stack_;

        /** prompt stack: copied chain of vsm prompt stack frames
         *
         *  Note: frames in this stack may point to members of @ref template_stack_.
         **/
        DVsmPromptContFrame * template_prompt_stack_ = nullptr;

        /** vsm program counter at capture point.
         *  Continuation would begin with this vsm instruction.
         **/
        VsmInstr resume_pc_;

        /** vsm continuation at capture point **/
        VsmInstr resume_cont_;

        /** number of frames in the template **/
        std::uint32_t n_frame_ = 0;

        /** handler to re-install on invocation; null for a composable
         *  continuation.  See @ref on_closure
         **/
        DClosure * on_closure_ = nullptr;

        /** `on return` clause re-installed with it **/
        DClosure * on_return_closure_ = nullptr;

        ///@}
    };

} /*namespace xo::scm*/

/* end DDelimitedContinuation.hpp */
