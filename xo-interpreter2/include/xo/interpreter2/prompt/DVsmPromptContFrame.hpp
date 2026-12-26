/** @file DVsmPromptContFrame.hpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#pragma once

#include "VsmInstr.hpp"
#include <xo/expression2/PromptExpr.hpp>
#include <xo/stringtable2/UniqueString.hpp>
#include <xo/alloc2/GCObject.hpp>

namespace xo::scm {
    class DClosure;

    /** @brief Saved VSM state during evaluation of a PromptExpr
     *
     *  A PromptExpr px marks the endpoint of a delimited continuation k,
     *  and gives it a name nk.
     *
     *  The continuation k /ends/ at the point where a "full continuation"
     *  would invoke PromptExpr's continuation.
     *
     *  k begins at the location, within the body of px, of a CaptureExpr that
     *  uses the name nk.
     **/
    class DVsmPromptContFrame {
    public:
        using AGCObjectVisitor = xo::mm::AGCObjectVisitor;
        using VisitReason = xo::mm::VisitReason;
        using AAllocator = xo::mm::AAllocator;
        using AGCObject = xo::mm::AGCObject;

    public:
        /** @defgroup scm-vsmpromptcontframe-ctors constructors **/
        ///@{

        DVsmPromptContFrame(const DUniqueString * prompt_name,
                            obj<AGCObject> parent_stack,
                            DVsmPromptContFrame * parent_prompt_stack,
                            DClosure * on_closure,
                            DClosure * on_return_closure,
                            VsmInstr cont);

        /** create instance using memory from allocator @p mm **/
        static DVsmPromptContFrame * _make(obj<AAllocator> mm,
                                           const DUniqueString * prompt_name,
                                           obj<AGCObject> parent_stack,
                                           DVsmPromptContFrame * parent_prompt_stack,
                                           DClosure * on_closure,
                                           DClosure * on_return_closure,
                                           VsmInstr cont);

        /** create instance using memory from allocator @p mm **/
        template <typename Facet = AGCObject>
        static obj<Facet,DVsmPromptContFrame> make(obj<AAllocator> mm,
                                                   const DUniqueString * prompt_name,
                                                   obj<AGCObject> parent_stack,
                                                   DVsmPromptContFrame * parent_prompt_stack,
                                                   DClosure * on_closure,
                                                   DClosure * on_return_closure,
                                                   VsmInstr cont) {
            return obj<Facet,DVsmPromptContFrame>(_make(mm, prompt_name, parent_stack,
                                                        parent_prompt_stack,
                                                        on_closure, on_return_closure,
                                                        cont));
        }

        ///@}
        /** @defgroup scm-vsmpromptcontframe-access-methods access methods **/
        ///@{

        const DUniqueString * prompt_name() const noexcept { return prompt_name_; }
        obj<AGCObject> parent_stack() const noexcept { return parent_stack_; }
        DVsmPromptContFrame * parent_prompt_stack() const noexcept { return parent_prompt_stack_; }
        VsmInstr cont() const noexcept { return cont_; }

        /** handler for a perform to this prompt, or null.  See issues/08 **/
        DClosure * on_closure() const noexcept { return on_closure_; }
        /** handler run when this prompt's body completes normally, or null **/
        DClosure * on_return_closure() const noexcept { return on_return_closure_; }

        /** AVsmFrame::parent(): the stack chain, not the prompt chain **/
        obj<AGCObject> parent() const noexcept { return parent_stack_; }

        ///@}
        /** @defgroup scm-vsmpromptcontframe-general-methods general methods **/
        ///@{

        /** set the prompt chain link on a COPY, during continuation splice **/
        void assign_parent_prompt_stack(DVsmPromptContFrame * x) noexcept {
            this->parent_prompt_stack_ = x;
        }

        ///@}
        /** @defgroup scm-vsmpromptcontframe-vsmframe-facet vsmframe facet **/
        ///@{

        /** copy this frame from @p mm, with @p new_parent as the copy's
         *  parent link.  See AVsmFrame.
         *
         *  Does not copy parent_prompt_stack_, since in practice that value have
         *  to be patched to point at copied chain of stack frames.
         **/
        obj<AGCObject> shallow_copy_with_parent(obj<AAllocator> mm,
                                                obj<AGCObject> new_parent) const;

        ///@}
        /** @defgroup scm-vsmpromptcontframe-printable-facet printable facet **/
        ///@{

        /** structured pretty-printing: render into @p sink **/
        void pretty(xo::pp::PpSink & sink) const;

        ///@}
        /** @defgroup scm-vsmpromptcontframe-gcobject-facet gcobject facet **/
        ///@{

        DVsmPromptContFrame * gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept;
        void visit_gco_children(VisitReason reason, obj<AGCObjectVisitor> gc) noexcept;

        ///@}

    private:
        /** @defgroup scm-vsmpromptcontframe-members member variables **/
        ///@{

        /** prompt name: use this name to specify an endpoint for a delimited continuation.
         *  The continuation proceeds from some point within the body of the prompt
         *  that established this frame.
         **/
        const DUniqueString * prompt_name_ = nullptr;
        /** saved VSM stack; restore when this frame consumed **/
        obj<AGCObject> parent_stack_;
        /** parent VSM prompt stack; restore when this frame consumed **/
        DVsmPromptContFrame * parent_prompt_stack_ = nullptr;

        /** `on (v, k) ..` clause as a closure; null when the prompt has none **/
        DClosure * on_closure_ = nullptr;

        /** `on return (x) ..` clause as a closure; null when the prompt has
         *  none.  Applied by @code _do_prompt_cont_op @endcode, which is the
         *  normal-completion path
         **/
        DClosure * on_return_closure_ = nullptr;

        /** saved continuation; restore when this frame consumed **/
        VsmInstr cont_;

        ///@}
    };
} /*namespace xo::scm*/

/* end DVsmPromptContFrame.hpp */
