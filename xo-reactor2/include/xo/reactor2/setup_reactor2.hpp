/** @file setup_reactor2.hpp
 *
 *  @author Roland Conybeare, Aug 2026
 **/

#include <xo/alloc2/Collector.hpp>

namespace xo::process {
    class SetupReactor2 {
    public:
        using ACollector = xo::mm::ACollector;

    public:
        static bool register_facets();

        /** install reactor2's AGCObject-supporting types with collector @p gc.
         *  Every type that supports AGCObject must be installed -- see the
         *  body
         **/
        static bool register_types(obj<ACollector> gc);
    };

} /*namespace xo::process*/

/* end setup_reactor2.hpp */
