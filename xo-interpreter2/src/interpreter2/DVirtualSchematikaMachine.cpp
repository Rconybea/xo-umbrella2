/** @file DVirtualSchematikaMachine.cpp
 *
 *  @author Roland Conybeare, Jan 2026
 **/

#include "VirtualSchematikaMachine.hpp"
#include "Closure.hpp"
#include "DelimitedContinuation.hpp"
#include "DPrimitive_gco_2_gco_gco.hpp"
#include "DPrimitive_gco_3_dict_string_gco.hpp"
#include "VsmApplyClosureFrame.hpp"
#include "VsmApplyFrame.hpp"
#include "VsmDefContFrame.hpp"
#include "VsmEvalArgsFrame.hpp"
#include "VsmIfElseContFrame.hpp"
#include "VsmPerformContFrame.hpp"
#include "VsmPromptContFrame.hpp"
#include "VsmRcx.hpp"
#include "VsmSeqContFrame.hpp"
#include <xo/expression2/ApplyExpr.hpp>
#include <xo/expression2/Constant.hpp>
#include <xo/expression2/DefineExpr.hpp>
#include <xo/expression2/LambdaExpr.hpp>
#include <xo/expression2/PromptExpr.hpp>
#include <xo/expression2/SequenceExpr.hpp>
#include <xo/expression2/CaptureExpr.hpp>
#include <xo/expression2/PerformExpr.hpp>
#include <xo/numeric/NumericDispatch.hpp>
#include <xo/procedure2/Primitive_gco_0.hpp>
#include <xo/procedure2/Primitive_gco_1_gco.hpp>
#include <xo/procedure2/Primitive_gco_2_gco_gco.hpp>
#include <xo/procedure2/Primitive_gco_3_dict_string_gco.hpp>
#include <xo/procedure2/RuntimeContext.hpp>
#include <xo/gc/X1Collector.hpp>
#include <xo/object2/Boolean.hpp>
#include <xo/object2/Dictionary.hpp>
#include <xo/object2/Integer.hpp>
#include <xo/object2/List.hpp>
#include <xo/object2/Sequence.hpp>
#include <xo/stringtable2/UniqueString.hpp>
#include <xo/alloc2/Arena.hpp>
#include <xo/alloc2/CollectorTypeRegistry.hpp>
#include <xo/printable2/Printable.hpp>
#include <xo/reflect/Reflect.hpp>
#include <xo/facet/FacetRegistry.hpp>
#include <xo/indentlog2/print/PrettySink.hpp>
#include <xo/ppsink/scope.hpp>
#include <xo/ppsink/scope_macros.hpp>
#include <cassert>

namespace xo {
    using xo::pp::scope;
    using xo::pp::xtag;
    using xo::scm::DDictionary;
    using xo::print::APrintable;
    using xo::reflect::Reflect;
    using xo::mm::AGCObject;
    using xo::mm::MemorySizeInfo;
    using xo::mm::CollectorTypeRegistry;
    using xo::mm::AAllocator;
    using xo::mm::ACollector;
    using xo::mm::DX1Collector;
    using xo::mm::X1CollectorConfig;
    using xo::mm::DArena;
    using xo::facet::FacetRegistry;
    using xo::facet::TypeRegistry;
    using std::cout;

    namespace scm {

        bool
        VsmResult::is_error() const
        {
            return (*this->value() && obj<AGCObject,DRuntimeError>::from(*(this->value())));
        }

        namespace {
            /** helper function to create X1 collector instance **/
            abox<AAllocator,DX1Collector>
            vsm_make_gc(obj<AAllocator> aux_mm,
                        const X1CollectorConfig & config)
            {
                auto retval = abox<AAllocator,DX1Collector>::make(aux_mm, config);

                // establish the set of types that mm_ will be able to collect

                CollectorTypeRegistry::instance().install_types
                    (retval.to_op().to_facet<ACollector>());

                return retval;
            }

            /** result of @ref copy_frame_chain **/
            struct FrameChainCopy {
                /** innermost copy: the stack pointer to resume on **/
                obj<AGCObject> head_;
                /** innermost copied prompt frame, or the base prompt link when
                 *  the copied span contains no prompt frame of its own
                 **/
                DVsmPromptContFrame * prompt_stack_ = nullptr;
            };

            /** Using memory from @p mm,
             *  copy chain of VSM stack frames spanning [@p head, @p stop_at),
             *  copies are faithful except that the outermost frame will use
             *  @p new_parent as its parent link.
             *  Similarly, outermost embedded prompt frame will use
             *  @p new_parent_prompt_stack as its parent link.
             *
             *  Copy proceeds outermost-to-innermost,
             *  since each copy needs its parent's copy to exist already.
             *
             *  Pass 1 records the chain in a scratch DArray.
             *  Pass 2 scans the contents of the scratch array, but in reverse
             *  order to parent links (i.e. outermost-to-innermost).
             *
             *  *Prompt frames* in the copy get their prompt links rebuilt over the
             *  copies, starting from @p new_parent_prompt_stack.
             *
             *  The scratch array is an ordinary allocation,
             *  so lands in gen0 to-space.
             *
             *  @p n_frame sizes the scratch array.  DArray capacity is fixed at
             *  allocation, so an understated n_frame would silently truncate the
             *  chain; both bounds are checked against the walk.
             **/
            FrameChainCopy
            copy_frame_chain(obj<AAllocator> mm,
                             obj<AGCObject> head,
                             obj<AGCObject> stop_at,
                             obj<AGCObject> new_parent,
                             DVsmPromptContFrame * new_parent_prompt_stack,
                             std::uint32_t n_frame)
            {
                DArray * scratch = DArray::_empty(mm, n_frame);

                assert(scratch);

                /* push to scratch in innermost-to-outermost order */

                for (obj<AGCObject> frame = head;
                     frame && (frame.opaque_data() != stop_at.opaque_data());
                     frame = frame.to_facet<AVsmFrame>().parent())
                {
                    bool ok = scratch->push_back(mm, frame);
                    (void)ok;

                    assert(ok);
                }

                assert(scratch->size() == n_frame);

                /* scratch contains frames [head, stop_at)
                 * in innermost-to-outermost order.
                 *
                 * Next: copy stack frames + patch parent links,
                 * in outermost-to-innermost order
                 */

                obj<AGCObject> s = new_parent;
                DVsmPromptContFrame * p = new_parent_prompt_stack;

                for (auto i = scratch->size(); i-- > 0; ) {
                    /* */
                    s = ((*scratch)[i].to_facet<AVsmFrame>()
                                    .shallow_copy_with_parent(mm, s));

                    /* if stack frame is a prompt frame, weave it into new
                     * prompt stack.
                     */
                    if (auto pf = obj<AGCObject,DVsmPromptContFrame>::from(s)) {
                        pf->assign_parent_prompt_stack(p);
                        p = pf.data();
                    }
                }

                return FrameChainCopy{s, p};
            }

            /** innermost frame on @p prompt_stack named @p name, or null.
             *
             *  Names are interned DUniqueStrings, so identity is pointer
             *  equality -- the prompt frame's name and the capture's both come
             *  from ParserStateMachine::intern_string, against the one string
             *  table the machine owns
             **/
            DVsmPromptContFrame *
            find_prompt_frame(DVsmPromptContFrame * prompt_stack,
                              const DUniqueString * name)
            {
                for (DVsmPromptContFrame * p = prompt_stack;
                     p;
                     p = p->parent_prompt_stack())
                {
                    if (p->prompt_name() == name)
                        return p;
                }

                return nullptr;
            }

            /** number of frames in [@p head, @p stop_at),
             *  or -1 if the chain from @p head never reaches @p stop_at.
             *
             *  The walk, not a stored count, is authoritative: this is what
             *  establishes the n_frame that copy_frame_chain then checks its
             *  own walk against
             **/
            std::int64_t
            count_frames_to(obj<AGCObject> head, obj<AGCObject> stop_at)
            {
                std::int64_t n = 0;

                for (obj<AGCObject> frame = head;
                     ;
                     frame = frame.to_facet<AVsmFrame>().parent())
                {
                    if (frame.opaque_data() == stop_at.opaque_data())
                        return n;

                    if (!frame)
                        return -1;

                    ++n;
                }
            }
        }

        // NOTE: using heap here for {DX1Collector, DArena, DVsmRcx} instances
        //       (though DX1Collector allocations will be from explictly mmap'd memory)
        //
        DVirtualSchematikaMachine::DVirtualSchematikaMachine(const VsmConfig & config,
                                                             obj<AAllocator> aux_mm)
        : config_{config},
          self_vroot_{obj<AGCObject,DVirtualSchematikaMachine>(this)},
          aux_mm_{aux_mm},
          mm_(vsm_make_gc(aux_mm_, config.x1_config_)),
          rcx_(abox<ARuntimeContext,DVsmRcx>::make(aux_mm_, this)),
          reader_{config.rdr_config_, mm_.to_op(), aux_mm_}
        {
            {
                DArena * arena = new DArena(config_.error_config_);
                assert(arena);

                this->error_mm_.adopt(obj<AAllocator,DArena>(arena));
            }

            this->global_env_
                = obj<AGCObject,DGlobalEnv>(reader_.global_env());

            // TODO:
            // annoying to have to create self_vroot_ to appease
            // add_gc_root_poly() signature.
            // In practice gc won't modify the pointer
            // (instead traverses it to find +update children)
            //
            mm_.to_op().to_facet<ACollector>().add_gc_root_poly(&self_vroot_);
        }

        DVirtualSchematikaMachine *
        DVirtualSchematikaMachine::_make(obj<AAllocator> mm,
                                        const VsmConfig & config,
                                        obj<AAllocator> aux_mm)
        {
            void * mem = mm.alloc_for<DVirtualSchematikaMachine>();

            return new (mem) DVirtualSchematikaMachine(config, aux_mm);
        }

        obj<AGCObject,DVirtualSchematikaMachine>
        DVirtualSchematikaMachine::make(obj<AAllocator> mm,
                                       const VsmConfig & config,
                                       obj<AAllocator> aux_mm)
        {
            return obj<AGCObject,DVirtualSchematikaMachine>(
                                                           _make(mm, config, aux_mm));
        }

        obj<AAllocator>
        DVirtualSchematikaMachine::allocator() const noexcept
        {
            return mm_.to_op();
        }

        obj<AAllocator>
        DVirtualSchematikaMachine::error_allocator() const noexcept
        {
            return error_mm_.to_op();
        }

        StringTable *
        DVirtualSchematikaMachine::stringtable() noexcept
        {
            return reader_.stringtable();
        }

        bool
        DVirtualSchematikaMachine::is_at_toplevel() const noexcept
        {
            return reader_.is_at_toplevel();
        }

        void
        DVirtualSchematikaMachine::visit_pools(const MemorySizeVisitor & visitor) const
        {
            aux_mm_.visit_pools(visitor);
            mm_.visit_pools(visitor);
            error_mm_.visit_pools(visitor);
            reader_.visit_pools(visitor);
        }

        void
        DVirtualSchematikaMachine::begin_interactive_session()
        {
            reader_.begin_interactive_session();
        }

        void
        DVirtualSchematikaMachine::begin_batch_session()
        {
            reader_.begin_batch_session();
        }

        VsmResultExt
        DVirtualSchematikaMachine::read_eval_print(span_type input, bool eof)
        {
            if (input.empty()) {
                return VsmResultExt();
            }

            reader_.reset_result();

            auto [expr, remaining, tk_error]
                = reader_.read_expr(input, eof);

            if (!expr) {
                if (tk_error.is_error()) {
                    // tokenizer error -> convert to runtime error

                    DString * src = DString::from_view(mm_.to_op(), tk_error.src_function());
                    DString * msg = tk_error.report_to_string(mm_.to_op());

                    auto error = obj<AGCObject,DRuntimeError>(DRuntimeError::_make(mm_.to_op(), src, msg));

                    this->value_ = VsmResult(error);

                    {
                        obj<APrintable> error_pr
                            = FacetRegistry::instance().variant<APrintable,AGCObject>(error);

                        /* ppsink, not legacy ppstate_standalone.  This and its
                         * sibling in run() below were the only two PRODUCTION
                         * sites in the cluster rendering an obj<APrintable>
                         * through the deprecated protocol.
                         *
                         * It would not have failed to COMPILE once
                         * ppdetail_Printable.hpp goes -- ppdetail falls
                         * through to a generic fallback -- it would just have
                         * started printing garbage.  Measured 2026-08-12; see
                         * .xo-backlog/xo-printable2/issues/01-aprintable-pretty-ppsink.md
                         *
                         * complete() is what prettyn()'s trailing newline
                         * becomes: it terminates the record and drains it to
                         * the attached streambuf.
                         *
                         * PpConfig::colored(), NOT PpConfig():
                         *  - the default ctor leaves logbuf_config_ default-
                         *    constructed, so LogBuffer::write_span asserts on
                         *    the first real record (caught by
                         *    VirtualSchematikaMachine-const1, 2026-08-12);
                         *    the factories are what size the arena.
                         *  - colored, because legacy tag_config::
                         *    tag_color_enabled defaults TRUE
                         *    (xo-indentlog/.../tag_config.hpp:29), so this
                         *    site was already colouring its tags.
                         */
                        xo::pp::PrettySink pps(xo::pp::PpConfig::colored(), cout.rdbuf());

                        pps.pp(error_pr);
                        pps.complete();
                    }

                    return VsmResultExt(value_, remaining);
                } else {
                    // incomplete input
                    return VsmResultExt(VsmResult(), remaining);
                }
            }

            // here: have obtained complete input expression

            const VsmResult & evalresult = this->start_eval(expr);

            if (evalresult.is_error()) {
                // TODO: print error here

                return VsmResultExt(evalresult, remaining);
            }

            assert(evalresult.is_value());

            obj<AGCObject> value = evalresult.result_;

            assert(value);

            {
                obj<APrintable> value_pr
                    = FacetRegistry::instance().variant<APrintable,AGCObject>(value);

                /* ppsink; see the sibling site in read_eval_print() above.
                 * This is the one that prints every toplevel VALUE, so it is
                 * the more visible of the two.
                 */
                xo::pp::PrettySink pps(xo::pp::PpConfig::colored(), cout.rdbuf());

                pps.pp(value_pr);
                pps.complete();
            }

            return VsmResultExt(evalresult, remaining);
        }

        const VsmResult &
        DVirtualSchematikaMachine::start_eval(obj<AExpression> expr)
        {
            this->pc_ = VsmInstr::c_eval;
            this->expr_ = expr;
            this->value_ = VsmResult(obj<AGCObject>());
            this->cont_ = VsmInstr::c_halt;

            this->run();

            return value_;
        }

        void
        DVirtualSchematikaMachine::run()
        {
            while (this->execute_one())
                ;
        }

        bool
        DVirtualSchematikaMachine::execute_one()
        {
            scope log(XO_DEBUG_(config_.debug_flag_));

            log && log(xtag("pc", pc_),
                       xtag("cont", cont_));

            auto expr_pr = expr_.to_facet<APrintable>();
            if (expr_pr)
                log && log(xtag("expr", expr_pr));

            if (value_.value()) {
                auto value_pr
                    = const_cast<obj<AGCObject> *>(value_.value())->to_facet<APrintable>();
                if (value_pr)
                    log && log(xtag("value", value_pr));
            } else {
                log && log("value not present or tk error");
            }

            auto stack_pr = stack_.to_facet<APrintable>();
            if (stack_pr)
                log && log(xtag("stack", stack_pr));

            switch (pc_.opcode()) {
            case vsm_opcode::sentinel:
            case vsm_opcode::halt:
            case vsm_opcode::N:
                return false;
            case vsm_opcode::eval:
                _do_eval_op();
                break;
            case vsm_opcode::apply:
                _do_apply_op();
                break;
            case vsm_opcode::evalargs:
                _do_evalargs_op();
                break;
            case vsm_opcode::def_cont:
                _do_def_cont_op();
                break;
            case vsm_opcode::apply_cont:
                _do_apply_cont_op();
                break;
            case vsm_opcode::ifelse_cont:
                _do_ifelse_cont_op();
                break;
            case vsm_opcode::perform_cont:
                _do_perform_cont_op();
                break;
            case vsm_opcode::prompt_cont:
                _do_prompt_cont_op();
                break;
            case vsm_opcode::seq_cont:
                _do_seq_cont_op();
                break;
            }

            return true;
        }

        void
        DVirtualSchematikaMachine::_do_eval_op()
        {
            switch(expr_.extype()) {
            case exprtype::invalid:
            case exprtype::N:
                break;
            case exprtype::constant:
                _do_eval_constant_op();
                break;
            case exprtype::define:
                _do_eval_define_op();
                break;
            case exprtype::lambda:
                _do_eval_lambda_op();
                break;
            case exprtype::variable:
                _do_eval_variable_op();
                break;
            case exprtype::varref:
                _do_eval_varref_op();
                break;
            case exprtype::apply:
                _do_eval_apply_op();
                break;
            case exprtype::ifexpr:
                _do_eval_if_else_op();
                break;
            case exprtype::prompt:
                _do_eval_prompt_op();
                break;
            case exprtype::capture:
                _do_eval_capture_op();
                break;
            case exprtype::perform:
                _do_eval_perform_op();
                break;
            case exprtype::sequence:
                _do_eval_sequence_op();
                break;
            }
        }

        void
        DVirtualSchematikaMachine::_do_eval_constant_op()
        {
            auto expr
                = obj<AExpression,DConstant>::from(expr_);

            this->value_ = VsmResult(expr.data()->value());

            this->pc_ = this->cont_;
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_eval_define_op()
        {
            scope log(XO_DEBUG_(true));

            auto def_expr
                = obj<AExpression,DDefineExpr>::from(expr_);

            if (local_env_) {
                // nested defines implemented by rewriting,
                // so this branch should be unreachable

                assert(false);
            } else {
                // top-level define

                // .stack_ --+
                //           |
                //           v
                //           +------DVsmDefContFrame------+
                //           | .parent x | .cont | .def x |
                //           +---------|-+-------+------|-+
                //                     |                |
                //  ParserStack* <-----/                |
                //                                      |
                //                                      v
                //                                 DDefineExpr

                /* stack frame for nested continuation
                 * (to perform assignment)
                 */
                auto defcont_frame
                    = DVsmDefContFrame::make(mm_.to_op(),
                                             this->stack_ /*saved stack*/,
                                             this->cont_ /*saved cont*/,
                                             def_expr.data() /*saved expr*/);

                this->stack_ = defcont_frame;

                // setup evaluation of rhs

                this->expr_ = def_expr->rhs();
                this->pc_ = VsmInstr::c_eval;
                this->cont_ = VsmInstr::c_def_cont;
            }
        }

        void
        DVirtualSchematikaMachine::_do_def_cont_op()
        {
            // see DVsmDefContFrame

            auto frame = obj<AGCObject,DVsmDefContFrame>::from(stack_);

            assert(frame);
            assert(value_.is_value());

            // TODO: verify that value satisfies expected type ?

            DVariable * lhs = frame->def_expr()->lhs();
            obj<AGCObject> rhs = *value_.value();

            assert(lhs->path().is_global());

            global_env_->assign_value(mm_.to_op(), lhs->path(), rhs);

            // TODO: unfortunate const_cast here, because obj<> doesn't support const DRepr yet
            this->value_ = VsmResult(obj<AGCObject,DUniqueString>(const_cast<DUniqueString*>(lhs->name())));

            this->stack_ = frame->parent();
            this->pc_ = frame->cont();
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_eval_lambda_op()
        {
            // assuming bump allocator
            //
            //   +----------- DArray---------+ +-------------DLocalEnv-----------+ +-----DClosure-------+
            //   | .cap |.size | .elts_[]... |h| .parent x | .symtab x | .args x |h| .lambda x | .env x |
            //   +------+------+-------------+ +---------|-+---------|-+-------|-+ +---------|-+------|-+
            //   ^                             ^         |           |         |             |        |
            //   \-----------------------------|---------|-----------|---------/             |        |
            //                                 |         |           |                       |        |
            //                                 \---------|-----------|-----------------------|--------/
            //                                           |           |                       |
            //    <--------------------------------------/           |                       |
            //                                                       |                       |
            //                                                       v                       v
            //                                                 DLocalSymtab             DLambdaExpr
            //
            //    DClosure      runtime procedure (created below)
            //    DArray        bound non-local variables (established by VSM)
            //    DLocalEnv     local environment (copy ref from VSM state)
            //    h             alloc header
            //    DLocalSymtab  local symbol table (created by parser)
            //    DLambdaExpr   lambda expression (created by parser)
            //

            // will create DClosure with local_env_

            // local_env_
            // global_env_

            auto lambda
                = obj<AExpression,DLambdaExpr>::from(expr_);

            DClosure * closure = DClosure::make(mm_.to_op(),
                                                lambda.data(),
                                                local_env_.data());

            this->value_
                = VsmResult(obj<AGCObject>(obj<AGCObject,DClosure>(closure)));

            this->pc_ = this->cont_;
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_eval_variable_op()
        {
            // not implemented
            assert(false);
        }

        void
        DVirtualSchematikaMachine::_do_eval_varref_op()
        {
            auto var = obj<AExpression,DVarRef>::from(expr_);

            Binding b = var->path();

            obj<AGCObject> value;

            if (b.is_local() && local_env_) {
                value = local_env_->lookup_value(b);
            } else if (b.is_global()) {
                value = global_env_->lookup_value(b);
            }

            if (value) {
                this->value_ = VsmResult(value);

                this->pc_ = this->cont_;
                this->cont_ = VsmInstr::c_sentinel;
                return;
            }

            // no local or global binding

            auto error = DRuntimeError::make(mm_.to_op(),
                                             "_do_eval_varref_op",
                                             "no binding for variable");
            this->value_ = VsmResult(error);

            // for now: halt VSM execution
            // TODO: some combination of
            // 1. emit stack trace
            // 2. go to debugger
            // 3. have every vsm instruction check inputs for errors

            this->pc_ = VsmInstr::c_halt;
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_eval_apply_op()
        {
            // ApplyExpr in expr_ register

            // assuming bump allocator:
            //
            //   DArray                 VsmApplyFrame                 VsmEvalArgsFrame
            //   v                      v                             v
            //   +----------------------+-------+-------+----+--------+-------+-------+-------+
            //   | argument expressions | par x | cont1 | fn | args x | par x | cont2 | i_arg |
            //   +----------------------+-----|-+-------+----+------|-+-----|-+-------+-------+
            //   ^                      ^     |                     |       |
            //   |                      \-----------------------------------/
            //   \                            |                     /
            //    \------------------------------------------------/
            //                                /
            //   <---------------------------/
            //
            // - VsmEvalArgsFrame: owned by VSM, state for evalargs loop
            // - VsmApplyFrame:    owned by VSM, state for transferring control to called function
            // - DArray:           contains evaluated args; owned by called primitive
            // - cont2:            always c_apply
            //

            auto apply = obj<AExpression,DApplyExpr>::from(expr_);

            // accumulate evaluated arguments here
            DArray * args = DArray::_empty(mm_.to_op(),
                                           apply->n_args());

            // TODO: check function signature

            DVsmApplyFrame * apply_frame
                = DVsmApplyFrame::_make(mm_.to_op(), stack_, cont_, args);

            auto evalargs_frame
                = DVsmEvalArgsFrame::make(mm_.to_op(),
                                          apply_frame, VsmInstr::c_apply, apply.data(), -1);

            this->stack_ = evalargs_frame;

            // Setup evaluation of first argument.  No new stack for this.

            this->expr_ = apply->fn();
            this->pc_   = VsmInstr::c_eval;
            this->cont_ = VsmInstr::c_evalargs;
        }

        void
        DVirtualSchematikaMachine::_do_eval_if_else_op()
        {
            // control:
            //   self -> eval(test) -> ifelse_cont -> eval(when_true)
            //                                     -> eval(when_false)

            auto ifelse_expr = obj<AExpression,DIfElseExpr>::from(expr_);

            obj<AGCObject,DVsmIfElseContFrame> ifelse_frame
                (DVsmIfElseContFrame::make(mm_.to_op(),
                                           stack_, cont_, ifelse_expr.data()));

            this->stack_ = ifelse_frame;
            this->expr_ = ifelse_expr->test();
            this->pc_ = VsmInstr::c_eval;
            this->cont_ = VsmInstr::c_ifelse_cont;
        }

        void
        DVirtualSchematikaMachine::_do_eval_prompt_op()
        {
            // control:
            //   self -> eval(body) -?-> _do_prompt_cont_op
            //
            // Body may invoke continuation delimited by this prompt.
            // In that case the "-?-> ..." suffix is usurped

            // vsm:
            //   pc:           eval
            //   expr:         e = prompt{name=n, body=b}
            //   stack:        S
            //   prompt_stack: PS
            //   cont:         k

            auto prompt_expr = obj<AExpression,DPromptExpr>::from(expr_);

            /* the handler clauses are lambdas, and closing one over the
             * current environment is a direct construction -- no stepping, no
             * recursion -- so both are built here rather than needing opcodes
             * of their own.  _do_eval_lambda_op does exactly this
             */
            DClosure * on_closure = nullptr;
            {
                auto on_lambda
                    = obj<AExpression,DLambdaExpr>::from(prompt_expr->on_expr());

                if (on_lambda) {
                    on_closure = DClosure::make(mm_.to_op(),
                                                on_lambda.data(),
                                                local_env_.data());
                }
            }

            DClosure * on_return_closure = nullptr;
            {
                auto on_return_lambda
                    = (obj<AExpression,DLambdaExpr>::from
                       (prompt_expr->on_return_expr()));

                if (on_return_lambda) {
                    on_return_closure = DClosure::make(mm_.to_op(),
                                                       on_return_lambda.data(),
                                                       local_env_.data());
                }
            }

            auto prompt_frame
                = DVsmPromptContFrame::make(mm_.to_op(),
                                            prompt_expr->name(),
                                            this->stack_,
                                            this->prompt_stack_,
                                            on_closure,
                                            on_return_closure,
                                            this->cont_);

            this->stack_ = prompt_frame;
            this->prompt_stack_ = prompt_frame.data();
            this->expr_ = prompt_expr->body();
            this->pc_ = VsmInstr::c_eval;
            this->cont_ = VsmInstr::c_prompt_cont;

            // vsm:
            //   pc:           eval
            //   expr:         b
            //   stack:        S.f,  f = promptcont{S, PS, k, e}
            //   prompt_stack: PS.f
            //   cont:         kprompt
        }

        void
        DVirtualSchematikaMachine::_do_eval_perform_op()
        {
            // control:
            //   self -> eval(value) -> _do_perform_cont_op
            //
            // The value is evaluated FIRST, and in the performer's own
            // context: it is the performer's data, not the handler's

            // vsm:
            //   pc:    eval
            //   expr:  e = perform{name=n, value=ve}
            //   stack: S
            //   cont:  k

            auto perform_expr = obj<AExpression,DPerformExpr>::from(expr_);

            assert(perform_expr);

            auto frame
                = DVsmPerformContFrame::make(mm_.to_op(),
                                             this->stack_,
                                             this->cont_,
                                             perform_expr.data());

            this->stack_ = frame;
            this->expr_ = perform_expr->value_expr();
            this->pc_ = VsmInstr::c_eval;
            this->cont_ = VsmInstr::c_perform_cont;

            // vsm:
            //   pc:    eval
            //   expr:  ve
            //   stack: S.f,  f = performcont{S, k, e}
            //   cont:  kperform
        }

        void
        DVirtualSchematikaMachine::_do_perform_cont_op()
        {
            // vsm:
            //   pc:           perform_cont
            //   value:        v, the evaluated operand
            //   stack:        S.f,  f = performcont{S, k, e}
            //   prompt_stack: PS

            auto frame = obj<AGCObject,DVsmPerformContFrame>::from(stack_);

            assert(frame);
            assert(value_.is_value());

            const DPerformExpr * perform_expr = frame->perform_expr();

            assert(perform_expr);

            const auto name = (perform_expr->name()
                               ? std::string_view(*perform_expr->name())
                               : std::string_view(""));

            /* POP THIS FRAME FIRST.  The resumption is the continuation of the
             * perform EXPRESSION, so it must not contain the frame that was
             * only there to evaluate the operand -- resuming through that
             * would re-enter perform_cont and perform all over again
             */
            this->stack_ = frame->parent();
            this->cont_ = frame->cont();

            DVsmPromptContFrame * delimiter
                = find_prompt_frame(prompt_stack_, perform_expr->name());

            if (!delimiter) {
                const std::string descr = tostr("no enclosing prompt for perform",
                                                xtag("prompt_name", name));

                this->value_ = VsmResult(DRuntimeError::make(mm_.to_op(),
                                                             "_do_perform_cont_op",
                                                             descr.c_str()));
                this->pc_ = VsmInstr::c_halt;
                this->cont_ = VsmInstr::c_sentinel;
                return;
            }

            DClosure * on_closure = delimiter->on_closure();

            if (!on_closure) {
                /* RC, 2026-12-25: a runtime error, matching the no-enclosing-
                 * prompt case above.  The alternative -- skipping clause-less
                 * prompts during the name search, so an outer handler catches
                 * the operation -- would make find_prompt_frame name-AND-
                 * clause sensitive and push the diagnostic further from its
                 * cause
                 */
                const std::string descr = tostr("prompt has no `on` clause to"
                                                " handle perform",
                                                xtag("prompt_name", name));

                this->value_ = VsmResult(DRuntimeError::make(mm_.to_op(),
                                                             "_do_perform_cont_op",
                                                             descr.c_str()));
                this->pc_ = VsmInstr::c_halt;
                this->cont_ = VsmInstr::c_sentinel;
                return;
            }

            /* the resumption: the same [stack_, delimiter) span a capture
             * takes, copied for the same reason -- it must survive being
             * resumed more than once
             */
            obj<AGCObject> stop_at = obj<AGCObject,DVsmPromptContFrame>(delimiter);

            const std::int64_t n_frame = count_frames_to(stack_, stop_at);

            assert(n_frame >= 0);

            auto templ = copy_frame_chain(mm_.to_op(),
                                          stack_,
                                          stop_at,
                                          obj<AGCObject>() /*new_parent*/,
                                          nullptr /*new_parent_prompt_stack*/,
                                          static_cast<std::uint32_t>(n_frame));

            auto k = DDelimitedContinuation::make(mm_.to_op(),
                                                  perform_expr->name(),
                                                  templ.head_,
                                                  templ.prompt_stack_,
                                                  this->cont_ /*resume_pc*/,
                                                  VsmInstr::c_sentinel /*resume_cont*/,
                                                  static_cast<std::uint32_t>(n_frame),
                                                  /* the resumption CARRIES the
                                                   * handler, so invoking it
                                                   * re-installs this prompt --
                                                   * a deep handler (issues/10)
                                                   */
                                                  delimiter->on_closure(),
                                                  delimiter->on_return_closure());

            /* ABANDON the delimited context.  This is the whole difference from
             * capture: control does NOT return to the performer.  The frames
             * between here and the delimiter, and the delimiter itself, are
             * simply dropped -- Cheney-on-the-MTA collects them (../spec.md)
             */
            obj<AGCObject> value = *value_.value();

            this->stack_ = delimiter->parent_stack();
            this->prompt_stack_ = delimiter->parent_prompt_stack();

            /* apply the handler to (v, k).  Its result becomes the value of the
             * PROMPT expression, so the call returns to the delimiter's saved
             * continuation.  The `on return` clause does NOT run: the body did
             * not complete normally
             */
            DArray * args = DArray::_empty(mm_.to_op(), 2);

            assert(args);

            args->push_back(mm_.to_op(), value);
            args->push_back(mm_.to_op(), obj<AGCObject,DDelimitedContinuation>(k));

            this->fn_ = obj<AGCObject,DClosure>(on_closure);
            this->args_ = obj<AGCObject,DArray>(args);
            this->pc_ = VsmInstr::c_apply;
            this->cont_ = delimiter->cont();

            // vsm:
            //   pc:           apply
            //   fn:           the prompt's `on` closure
            //   args:         [v, k]
            //   stack:        S0, the stack the PROMPT was pushed over
            //   prompt_stack: PS0, likewise
            //   cont:         the prompt's saved continuation
        }

        void
        DVirtualSchematikaMachine::_do_eval_capture_op()
        {
            // control:
            //   self -> k   (an ordinary return: the capture's VALUE is the
            //                captured continuation)
            //
            // A capture does NOT abandon its context.  Control continues
            // straight through it, which is precisely why the template is
            // copied HERE: that ordinary return path runs back through the
            // original frames and mutates them (RC, 2026-12-23)

            // vsm:
            //   pc:           eval
            //   expr:         e = capture{name=n}
            //   stack:        S = D.F..,  D = promptcont{name=n, ..}
            //   prompt_stack: PS
            //   cont:         k

            auto capture_expr = obj<AExpression,DCaptureExpr>::from(expr_);

            assert(capture_expr);

            DVsmPromptContFrame * delimiter
                = find_prompt_frame(prompt_stack_, capture_expr->name());

            if (!delimiter) {
                /* a user error, not an interpreter defect: the prompt a capture
                 * names may be established by a caller, so the parser cannot
                 * decide this (issues/05)
                 */
                const auto name = (capture_expr->name()
                                   ? std::string_view(*capture_expr->name())
                                   : std::string_view(""));

                /* mm_, not error_mm_: the error lands in value_, which gc
                 * traverses, so it must be gc memory.  Same as
                 * _do_eval_varref_op and _do_ifelse_cont_op.
                 *
                 * descr is a named local because make() takes const char * and
                 * copies it
                 */
                const std::string descr = tostr("no enclosing prompt for capture",
                                                xtag("prompt_name", name));

                this->value_
                    = VsmResult(DRuntimeError::make(mm_.to_op(),
                                                    "_do_eval_capture_op",
                                                    descr.c_str()));
                this->pc_ = VsmInstr::c_halt;
                this->cont_ = VsmInstr::c_sentinel;
                return;
            }

            /* k cuts AT the delimiter, so the captured span runs from here out
             * to, but excluding, that frame (../spec.md)
             */
            obj<AGCObject> stop_at = obj<AGCObject,DVsmPromptContFrame>(delimiter);

            const std::int64_t n_frame = count_frames_to(stack_, stop_at);

            /* the delimiter is on prompt_stack_, so it is necessarily on the
             * frame chain too: evaluating a prompt pushes the one frame onto
             * both, and every frame since is parented on it
             */
            assert(n_frame >= 0);

            /* the pristine template.  Its outermost frame takes a null parent,
             * which is what terminates the walk in _do_call_delim_cont_op --
             * that one re-parents the copy onto a freshly pushed delimiter
             */
            auto templ = copy_frame_chain(mm_.to_op(),
                                          stack_,
                                          stop_at,
                                          obj<AGCObject>() /*new_parent*/,
                                          nullptr /*new_parent_prompt_stack*/,
                                          static_cast<std::uint32_t>(n_frame));

            /* resume where the capture RETURNS -- the registers an ordinary leaf
             * evaluation leaves behind (cf _do_eval_constant_op).  So invoking
             * k with v resumes as though `capture n` had yielded v
             */
            auto k = DDelimitedContinuation::make(mm_.to_op(),
                                                  capture_expr->name(),
                                                  templ.head_,
                                                  templ.prompt_stack_,
                                                  this->cont_ /*resume_pc*/,
                                                  VsmInstr::c_sentinel /*resume_cont*/,
                                                  static_cast<std::uint32_t>(n_frame),
                                                  nullptr /*on_closure*/,
                                                  nullptr /*on_return_closure*/);

            this->value_ = VsmResult(obj<AGCObject,DDelimitedContinuation>(k));
            this->pc_ = this->cont_;
            this->cont_ = VsmInstr::c_sentinel;

            // vsm:
            //   pc:           k
            //   value:        the continuation
            //   stack:        S   (unchanged: a capture abandons nothing)
            //   prompt_stack: PS  (unchanged)
            //   cont:         sentinel
        }

        void
        DVirtualSchematikaMachine::_do_eval_sequence_op()
        {
            // stack:
            //
            //   VsmEvalSequence
            //   v
            //   +-------+------+-------+-------+
            //   | par x | cont |  seq  | i_elt |
            //   +-----|-+------+-------+-------+
            //         |
            //   <-----/
            //

            auto seq_expr = obj<AExpression,DSequenceExpr>::from(expr_);

            if (seq_expr->size() == 0) {
                /* an empty sequence -- `{ }` -- evaluates to nil.
                 *
                 * This branch used to install an EMPTY VsmResult, on the
                 * grounds that an empty sequence produces no value.  It was
                 * unreachable until .xo-backlog/xo-reader2/issues/04 made
                 * `{ }` parse, and it aborts as soon as it is reached:
                 * read_eval_print asserts evalresult.is_value().
                 *
                 * nil rather than no-value, because "every expression has a
                 * value" is the cheaper invariant -- the alternative makes
                 * absence viral through every consumer of a VsmResult
                 */
                this->value_ = VsmResult(DList::nil());
                this->pc_ = this->cont_;
                this->cont_ = VsmInstr::c_sentinel;
                return;
            }

            auto seqexpr_frame
                = DVsmSeqContFrame::make(mm_.to_op(),
                                         this->stack_ /*saved stack*/,
                                         this->cont_ /*saved cont*/,
                                         seq_expr.data() /*saved expr*/,
                                         0 /*index of seq element*/);

            this->stack_ = seqexpr_frame;

            // Setup evaluation of first sequence element

            this->expr_ = (*seq_expr.data())[0];
            this->pc_ = VsmInstr::c_eval;
            this->cont_ = VsmInstr::c_seq_cont;
        }

        void
        DVirtualSchematikaMachine::_do_apply_op()
        {
            // rcx_  : runtime context
            // fn_   : function to call
            // args_ : array of arguments

            // TODO: check argument types

            {
                auto closure = obj<AGCObject,DClosure>::from(fn_);

                if (closure) {
                    _do_call_closure_op();
                    return;
                }
            }

            {
                auto delim = obj<AGCObject,DDelimitedContinuation>::from(fn_);

                if (delim) {
                    _do_call_delim_cont_op();
                    return;
                }
            }

            _do_call_primitive_op();
        }

        void
        DVirtualSchematikaMachine::_do_call_closure_op()
        {
            // We need to preserve registers while evaluating
            // lambda body

            auto closure = obj<AGCObject,DClosure>::from(fn_);

            assert(closure);

            // TODO: for tail recursion:
            //       check whether stack_ already refers to a
            //       DVsmApplyClosureFrame instance, in which case
            //       we can just refer to it instead of pushing a new one

            if (cont_ == VsmInstr::c_apply_cont) {
                // we are making a tail call.
                // No need to preserve (stack, cont, local_env),
                // since continuation will restore on top of them
                // frame top stackframe anyway
            } else {
                auto frame
                    = DVsmApplyClosureFrame::make(mm_.to_op(),
                                                  stack_,
                                                  cont_,
                                                  local_env_.data());

                // push frame w/ saved vsm registers
                this->stack_ = frame;
                this->cont_ = VsmInstr::c_apply_cont;
            }

            auto lambda = closure->lambda();

            auto local_env
                = DLocalEnv::_make(mm_.to_op(),
                                   local_env_.data(),
                                   lambda->local_symtab(),
                                   args_.data());

            this->local_env_ = obj<AGCObject,DLocalEnv>(local_env);
            this->expr_ = lambda->body_expr();
            this->pc_ = VsmInstr::c_eval;
            // cont_ already established
        }

        void
        DVirtualSchematikaMachine::_do_call_primitive_op()
        {
            auto fn = fn_.to_facet<AProcedure>();

            this->value_ = VsmResult(fn.apply_nocheck(rcx_.to_op(), args_.data()));
            this->pc_ = cont_;
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_call_delim_cont_op()
        {
            // control:
            //   self -> resume_pc(k) -?-> _do_prompt_cont_op
            //
            // The resumed segment may itself invoke a continuation, in which
            // case the "-?-> ..." suffix is usurped, exactly as for a prompt

            // vsm:
            //   pc:           apply
            //   fn:           k = delimitedcontinuation{name=n, template=T}
            //   args:         [v]
            //   stack:        S
            //   prompt_stack: PS
            //   cont:         kc

            auto k = obj<AGCObject,DDelimitedContinuation>::from(fn_);

            assert(k);
            assert(args_ && (args_->size() == 1));

            // An EXIT frame, so that a normal return from the resumed segment
            // lands in /this/ caller's continuation.  Required, not optional:
            // every frame saves the cont_ in force when it was pushed, so the
            // outermost captured frame carries c_prompt_cont (the prompt set
            // that before evaluating its body) and therefore leaves via
            // _do_prompt_cont_op, which narrows stack_ to a prompt frame.
            //
            // It is deliberately NOT installed on prompt_stack_ below.  k is the
            // continuation of the prompt BODY, not of the prompt itself: the
            // resumed segment composes onto the invoker's continuation, and a
            // `capture n` inside it resolves against the INVOKER's prompts, not
            // against a prompt this invocation conjured up.  Re-installing here
            // would make k shift-flavoured; leaving it off keeps k composable,
            // which is the more primitive of the two -- `prompt n { k v }`
            // recovers the shift flavour, while nothing recovers composability
            // from a baked-in re-install (RC, 2026-12-25)
            // No clauses on the exit frame.  It is not the prompt: k is the
            // continuation of the BODY (issues/07), so whatever the handler
            // wants done with the resumption's result it does itself.  Giving
            // the exit frame an `on return` clause would re-apply it per
            // invocation, which is re-installing part of the handler by the
            // back door
            auto exit_frame
                = DVsmPromptContFrame::make(mm_.to_op(),
                                            k->prompt_name(),
                                            this->stack_,
                                            this->prompt_stack_,
                                            k->on_closure(),
                                            k->on_return_closure(),
                                            this->cont_);

            // execution runs through a copy: the template stays pristine, so that
            // k can be invoked again.  See DDelimitedContinuation
            auto copy = copy_frame_chain(mm_.to_op(),
                                         k->template_stack(),
                                         obj<AGCObject>() /*stop_at*/,
                                         exit_frame /*new_parent*/,
                                         (k->on_closure()
                                          ? exit_frame.data()
                                          : this->prompt_stack_),
                                         k->n_frame());

            this->value_ = VsmResult(args_->at(0));
            this->stack_ = copy.head_;
            this->prompt_stack_ = copy.prompt_stack_;
            this->pc_ = k->resume_pc();
            this->cont_ = k->resume_cont();

            // vsm:
            //   pc:           resume_pc(k)
            //   value:        v
            //   stack:        S.x.T',  x = exit frame{S, PS, kc, n},
            //                          T' = copy of T
            //   prompt_stack: innermost prompt frame in T', else PS unchanged
            //                 -- x is NOT on it
            //   cont:         resume_cont(k)
        }

        void
        DVirtualSchematikaMachine::_do_evalargs_op()
        {
            scope log(XO_DEBUG_(false));

            if (!value_.is_value()) {
                // error while evaluating function arg

                log.retroactively_enable();
                log && log("error in apply -> terminating app");

                this->pc_ = VsmInstr::c_halt;
                this->cont_ = VsmInstr::c_sentinel;
                return;
            }

            // here: nested evaluation succeeded

            // value of one of {fn, arg(i), ..} in fn(arg0 .. arg(n-1))
            //
            obj<AGCObject> value = *(value_.value());

            //            value_ in [i_arg]              value_
            //            .   (if i_arg >= 0)            .  (if i_arg = -1)
            //            .                              .
            //   DArray   .             VsmApplyFrame    .            VsmEvalArgsFrame
            //   v        v             v                v            v
            //   +----------------------+-------+-------+----+--------+-------+-------+--------+-------+
            //   | argument expressions | par o | cont1 | fn | args x | par o | cont2 | applyx | i_arg |
            //   +----------------------+-----|-+-------+----+------|-+-----|-+-------+--------+-------+
            //   ^                      ^     |                     |       |
            //   |                      \-----------------------------------/
            //   \                            |                     /
            //    \------------------------------------------------/
            //                                /
            //   <---------------------------/
            //
            // - VsmEvalArgsFrame: owned by VSM, state for evalargs loop
            // - VsmApplyFrame:    owned by VSM, state for transferring control to called function
            // - DArray:           contains evaluated args; owned by called primitive

            // - i_arg
            //     if -1:  value_ register holds function
            //     if >=0: value_ register holds i'th function argument
            //

            auto evalargs_frame
                = obj<AGCObject,DVsmEvalArgsFrame>::from(stack_);

            assert(evalargs_frame);

            int32_t i_arg = evalargs_frame->i_arg();

            DVsmApplyFrame * apply_frame = evalargs_frame->parent_apply();

            const DApplyExpr * apply_expr
                = evalargs_frame->apply_expr();

            if (i_arg == -1) {
                bool is_closure = obj<AGCObject,DClosure>::from(value);
                bool is_native_fn = value.try_to_facet<AProcedure>();
                bool is_continuation = obj<AGCObject,DDelimitedContinuation>::from(value);

                if (is_native_fn || is_closure || is_continuation) {
                    apply_frame->assign_fn(value);

                    i_arg = evalargs_frame->increment_arg();

                    // now i_arg is 0 -> evaluate that argument

                    if (i_arg >= static_cast<int32_t>(apply_expr->n_args())) {
                        // corner case: function with 0 arguments

                        this->fn_ = apply_frame->fn(); // = value;
                        this->args_ = obj<AGCObject,DArray>(apply_frame->args()); // empty

                        this->stack_ = apply_frame->parent();
                        this->pc_ = VsmInstr::c_apply;
                        this->cont_ = apply_frame->cont();

                        return;
                    } else {
                        this->expr_ = apply_expr->arg(i_arg);
                        this->pc_ = VsmInstr::c_eval;
                        this->cont_ = VsmInstr::c_evalargs;

                        return;
                    }
                } else {
                    // error - function position must deliver something with AProcedure,
                    // a DClosure, or a captured delimited continuation

                    log.retroactively_enable();
                    log("expected procedure in function position -> terminate");

                    assert(false);
                }
            } else {
                DArray * args = apply_frame->args();

                log && log(xtag("i_arg", i_arg), xtag("n_arg", args->size()), xtag("cap", args->capacity()));

                args->push_back(mm_.to_op(), value);

                i_arg = evalargs_frame->increment_arg();

                if (i_arg == static_cast<int32_t>(apply_expr->n_args())) {
                    // all apply-arguments have been evaluated
                    //  -> done with VsmEvalArgsFrame
                    //

                    this->fn_ = apply_frame->fn();
                    this->args_ = obj<AGCObject,DArray>(apply_frame->args());

                    this->stack_ = apply_frame->parent();
                    this->pc_ = VsmInstr::c_apply;
                    this->cont_ = apply_frame->cont();

                    return;

                } else {
                    this->expr_ = apply_expr->arg(i_arg);
                    this->pc_ = VsmInstr::c_eval;
                    this->cont_ = VsmInstr::c_evalargs;

                    return;
                }
            }

            // not implemented
            assert(false);
        }

        void
        DVirtualSchematikaMachine::_do_apply_cont_op()
        {
            // see DVsmApplyClosureFrame

            auto frame = obj<AGCObject,DVsmApplyClosureFrame>::from(stack_);

            assert(frame);

            this->stack_ = frame->parent();
            this->local_env_ = obj<AGCObject,DLocalEnv>(frame->local_env());
            this->pc_ = frame->cont();
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_ifelse_cont_op()
        {
            // pre: result of evaluating test condition in value_ register

            auto frame = obj<AGCObject,DVsmIfElseContFrame>::from(stack_);

            assert(frame);
            assert(value_.is_value());

            auto flag = obj<AGCObject,DBoolean>::from(*value_.value());

            if (flag.data()) {
                obj<AExpression> next_expr;
                {
                    if (flag->value()) {
                        // proceed with if-branch
                        next_expr = frame->ifelse_expr()->when_true();
                    } else {
                        // proceed with else-branch
                        next_expr = frame->ifelse_expr()->when_false();
                    }
                }

                this->stack_ = frame->parent();
                this->expr_ = next_expr;
                this->pc_ = VsmInstr::c_eval;
                this->cont_ = frame->cont();
            } else {
                auto error = DRuntimeError::make(mm_.to_op(),
                                                 "_do_ifelse_cont_op",
                                                 "expected boolean for test condition");
                this->value_ = VsmResult(error);

                // for now: halt VSM execution
                // TODO: some combination of
                // 1. emit stack trace
                // 2. go to debugger
                // 3. have every vsm instruction check inputs for errors

                this->pc_ = VsmInstr::c_halt;
                this->cont_ = VsmInstr::c_sentinel;
            }
        }

        void
        DVirtualSchematikaMachine::_do_prompt_cont_op()
        {
            auto frame = obj<AGCObject,DVsmPromptContFrame>::from(stack_);

            assert(frame);

            DClosure * on_return = frame->on_return_closure();

            this->stack_ = frame->parent_stack();
            this->prompt_stack_ = frame->parent_prompt_stack();

            if (on_return) {
                /* `on return (x) ..`: the body completed normally, so hand its
                 * value to the clause and let the clause's result become the
                 * prompt's.  Set up the call the way _do_apply_op's callers do
                 * -- fn_ + args_ + pc_ = apply -- with cont_ the frame's saved
                 * continuation, so the clause returns where the prompt would
                 * have
                 */
                assert(value_.is_value());

                DArray * args = DArray::_empty(mm_.to_op(), 1);

                assert(args);

                args->push_back(mm_.to_op(), *value_.value());

                this->fn_ = obj<AGCObject,DClosure>(on_return);
                this->args_ = obj<AGCObject,DArray>(args);
                this->pc_ = VsmInstr::c_apply;
                this->cont_ = frame->cont();

                return;
            }

            this->pc_ = frame->cont();
            this->cont_ = VsmInstr::c_sentinel;
        }

        void
        DVirtualSchematikaMachine::_do_seq_cont_op()
        {
            auto frame = obj<AGCObject,DVsmSeqContFrame>::from(stack_);

            assert(frame);

            uint32_t i_seq = 1 + frame->i_seq();

            auto seq_expr = frame->seq_expr();

            assert(seq_expr);

            if (i_seq == seq_expr->size()) {
                /* done with sequence
                 * value of sequence-expr is the value of the last expression in that sequence,
                 * which is already in the value_ register
                 */

                this->stack_ = frame->parent();
                this->pc_ = frame->cont();
                this->cont_ = VsmInstr::c_sentinel;

                return;
            } else {
                frame->incr_i_seq();

                this->expr_ = (*seq_expr)[i_seq];
                this->pc_ = VsmInstr::c_eval;
                this->cont_ = VsmInstr::c_seq_cont;

                return;
            }
         }

        std::size_t
        DVirtualSchematikaMachine::shallow_size() const noexcept
        {
            return sizeof(DVirtualSchematikaMachine);
        }

        DVirtualSchematikaMachine *
        DVirtualSchematikaMachine::gco_shallow_move(obj<AGCObjectVisitor> gc) noexcept
        {
            // need move-ctor on abox<..>
            //return gc.std_move_for(this);

            (void)gc;

            /** TODO: should be able to use gc.std_move_for(this) now
             *  that shallow_move uses move construction.
             *  DVirtualSchematikaMachine is (or can be made) moveable.
             **/

            assert(false);

            return nullptr;
        }

        void
        DVirtualSchematikaMachine::visit_gco_children(VisitReason reason,
                                                      obj<AGCObjectVisitor> gc) noexcept
        {
            reader_.visit_gco_children(reason, gc);

            gc.visit_child(reason, &stack_);
            gc.visit_child(reason, &prompt_stack_);
            gc.visit_poly_child(reason, &expr_);
            gc.visit_child(reason, &global_env_);
            gc.visit_child(reason, &local_env_);
            gc.visit_child(reason, &fn_);
            gc.visit_child(reason, &args_);
            if (value_.is_value()) {
                gc.visit_child(reason, const_cast<obj<AGCObject> *>(&value_.value_ref()));
            }
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end DVirtualSchematikaMachine.cpp */
