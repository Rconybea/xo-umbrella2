/** @file SetupInterpreter2.cpp
 *
 *  @author Roland Conybeare, Mar 2026
 **/

#include "SetupInterpreter2.hpp"
#include "Closure.hpp"
#include "DPrimitive_gco_2_gco_gco.hpp"
#include "GlobalEnv.hpp"
#include "LocalEnv.hpp"
#include "Primitive_gco_2_gco_gco.hpp"
#include "VsmApplyClosureFrame.hpp"
#include "VsmApplyFrame.hpp"
#include "VsmDefContFrame.hpp"
#include "VsmEvalArgsFrame.hpp"
#include "VsmIfElseContFrame.hpp"
#include "VsmFrame.hpp"
#include "VsmPrimitives.hpp"
#include "VsmRcx.hpp"
#include "VsmSeqContFrame.hpp"
#include "VsmPerformContFrame.hpp"
#include "VsmPromptContFrame.hpp"
#include "DelimitedContinuation.hpp"
#include <xo/printable2/detail/APrintable.hpp>
#include <xo/facet/FacetRegistry.hpp>
#include <xo/ppsink/scope.hpp>
#include <xo/ppsink/scope_macros.hpp>
#include <xo/reflectutil/typeseq.hpp>

namespace xo {
    using xo::pp::scope;
    using xo::mm::ACollector;
    using xo::mm::AAllocator;
    using xo::mm::AGCObject;
    using xo::print::APrintable;
    using xo::scm::AVsmFrame;
    using xo::facet::FacetRegistry;
    using xo::facet::impl_for;
    using xo::reflect::typeseq;
    using xo::pp::xtag;

    namespace scm {
        bool
        SetupInterpreter2::register_facets()
        {
            scope log(XO_DEBUG_(true));

            // VsmStqackFrame
            // +- VsmApplyFrame
            // +- VsmEvalArgsFrame
            // +- VsmApplyClosureFrame
            // +- VsmDefContFrame
            // +- VsmIfElseContFrame
            // \- VsmSeqContFrame

            FacetRegistry::register_impl<AGCObject, DVsmApplyFrame>();
            FacetRegistry::register_impl<APrintable, DVsmApplyFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmApplyFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmEvalArgsFrame>();
            FacetRegistry::register_impl<APrintable, DVsmEvalArgsFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmEvalArgsFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmApplyClosureFrame>();
            FacetRegistry::register_impl<APrintable, DVsmApplyClosureFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmApplyClosureFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmDefContFrame>();
            FacetRegistry::register_impl<APrintable, DVsmDefContFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmDefContFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmPerformContFrame>();
            FacetRegistry::register_impl<APrintable, DVsmPerformContFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmPerformContFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmIfElseContFrame>();
            FacetRegistry::register_impl<APrintable, DVsmIfElseContFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmIfElseContFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmSeqContFrame>();
            FacetRegistry::register_impl<APrintable, DVsmSeqContFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmSeqContFrame>();

            FacetRegistry::register_impl<AGCObject, DVsmPromptContFrame>();
            FacetRegistry::register_impl<APrintable, DVsmPromptContFrame>();
            FacetRegistry::register_impl<AVsmFrame, DVsmPromptContFrame>();

            FacetRegistry::register_impl<AGCObject, DDelimitedContinuation>();
            FacetRegistry::register_impl<APrintable, DDelimitedContinuation>();

            // LocalEnv (see xo-reader2/ for GlobalEnv)

            FacetRegistry::register_impl<AGCObject, DLocalEnv>();
            FacetRegistry::register_impl<APrintable, DLocalEnv>();

            // Procedure
            // \- Primitive_gco_2_gco_gco

            FacetRegistry::register_impl<AProcedure, DPrimitive_gco_2_gco_gco>();
            FacetRegistry::register_impl<AGCObject, DPrimitive_gco_2_gco_gco>();
            FacetRegistry::register_impl<APrintable, DPrimitive_gco_2_gco_gco>();

            // Closure

//            FacetRegistry::register_impl<AProcedure, DClosure>();  // if/when provided
            FacetRegistry::register_impl<AGCObject, DClosure>();
            FacetRegistry::register_impl<APrintable, DClosure>();


            // RuntimeContext
            // \- VsmRcx

            FacetRegistry::register_impl<ARuntimeContext, DVsmRcx>();

            log && log(xtag("DVsmApplyFrame.tseq", typeseq::id<DVsmApplyFrame>()));
            log && log(xtag("DVsmEvalArgsFrame.tseq", typeseq::id<DVsmEvalArgsFrame>()));
            log && log(xtag("DVsmApplyClosureFrame.tseq", typeseq::id<DVsmApplyClosureFrame>()));
            log && log(xtag("DVsmDefContFrame.tseq", typeseq::id<DVsmDefContFrame>()));
            log && log(xtag("DVsmPerformContFrame.tseq", typeseq::id<DVsmPerformContFrame>()));
            //log && log(xtag("DVsmDefContFrame.tseq", typeseq::id<DVsmDefContFrame>()));
            log && log(xtag("DVsmIfElseContFrame.tseq", typeseq::id<DVsmIfElseContFrame>()));
            log && log(xtag("DVsmSeqContFrame.tseq", typeseq::id<DVsmSeqContFrame>()));
            log && log(xtag("DClosure.tseq", typeseq::id<DClosure>()));
            log && log(xtag("DGlobalEnv.tseq", typeseq::id<DGlobalEnv>()));
            log && log(xtag("DLocalEnv.tseq", typeseq::id<DLocalEnv>()));
            log && log(xtag("DVsmRcx.tseq", typeseq::id<DVsmRcx>()));

            return true;
        }

        bool
        SetupInterpreter2::register_types(obj<ACollector> gc)
        {
            scope log(XO_DEBUG_(true));

            bool ok = true;

            /* every type that supports AGCObject must be installed here (RC,
             * designer, 2026-12-23).  install_type() is consulted only during
             * a collection cycle, so an omission is invisible until a
             * collection runs with such an object live -- it then asserts in
             * GCObjectStore::lookup_type().  Six were missing: DLocalEnv,
             * DVsmApplyClosureFrame, DVsmIfElseContFrame, DVsmSeqContFrame,
             * DVsmPromptContFrame and DPrimitive_gco_2_gco_gco.
             *
             * Keep this list in step with the register_impl<AGCObject,..>
             * calls in register_facets() above -- the two must match.  To
             * check, extract both name lists and diff them:
             *
             *   grep -oE 'register_impl<AGCObject, *D[A-Za-z_0-9]+' $S
             *   grep -oE 'install_type.impl_for<AGCObject, *D[A-Za-z_0-9]+' $S
             *
             * note the 0-9 in those character classes: leaving it out hides
             * DPrimitive_gco_2_gco_gco, which is how that one was missed on
             * the first pass.
             */
            ok &= gc.install_type(impl_for<AGCObject, DVsmApplyFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmEvalArgsFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmDefContFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmPerformContFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmApplyClosureFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmIfElseContFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmSeqContFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DVsmPromptContFrame>());
            ok &= gc.install_type(impl_for<AGCObject, DDelimitedContinuation>());

            ok &= gc.install_type(impl_for<AGCObject, DLocalEnv>());
            ok &= gc.install_type(impl_for<AGCObject, DPrimitive_gco_2_gco_gco>());

            ok &= gc.install_type(impl_for<AGCObject, DClosure>());

            return ok;
        }

        bool
        SetupInterpreter2::register_primitives(obj<ARuntimeContext> rcx,
                                               InstallSink sink,
                                               InstallFlags flags)
        {
            scope log(XO_DEBUG_(true));

            obj<AAllocator> mm = rcx.allocator();
            StringTable * stbl = rcx.stringtable();

            bool ok = true;

            ok = ok & (PrimitiveRegistry::install_aux
                       (sink,
                        VsmPrimitives::make_report_memory_use_pm(mm, stbl),
                        flags & InstallFlags::f_generalpurpose));

            return ok;
        }

    } /*namespace scm*/
} /*namespace xo*/

/* end SetupInterpreter2.cpp */
