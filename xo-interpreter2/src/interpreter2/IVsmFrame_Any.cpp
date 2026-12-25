/** @file IVsmFrame_Any.cpp
 *
 **/

#include "frame/IVsmFrame_Any.hpp"
#include <iostream>
#include <exception>

namespace xo {
namespace scm {

using xo::facet::DVariantPlaceholder;
using xo::facet::typeseq;
using xo::facet::valid_facet_implementation;

void
IVsmFrame_Any::_fatal()
{
    /* control here on uninitialized IVsmFrame_Any.
     * Initialized instance will have specific implementation type
     */
    std::cerr << "fatal"
              << ": attempt to call uninitialized"
              << " IVsmFrame_Any method"
              << std::endl;
    std::terminate();
}

typeseq
IVsmFrame_Any::s_typeseq = typeseq::id<DVariantPlaceholder>();

bool
IVsmFrame_Any::_valid
  = valid_facet_implementation<AVsmFrame, IVsmFrame_Any>();

// nonconst methods


} /*namespace scm*/
} /*namespace xo*/

/* end IVsmFrame_Any.cpp */
