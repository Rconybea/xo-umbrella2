/** @file NumericKind.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "NumericKind.hpp"

namespace xo {
    namespace reflect {
        const char *
        numeric_kind_descr(NumericKind x)
        {
            switch (x) {
            case NumericKind::nk_not_numeric:      return "not_numeric";
            case NumericKind::nk_signed_integer:   return "signed_integer";
            case NumericKind::nk_unsigned_integer: return "unsigned_integer";
            case NumericKind::nk_boolean:          return "boolean";
            case NumericKind::nk_character:        return "character";
            case NumericKind::nk_floating_point:   return "floating_point";
            }

            return "???";
        } /*numeric_kind_descr*/
    } /*namespace reflect*/
} /*namespace xo*/

/* end NumericKind.cpp */
