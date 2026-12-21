/** @file DPromptExpr.cpp
 *
 *  @author Roland Conybeare, Dec 2026
 **/

#include "DPromptExpr.hpp"

namespace xo::scm {
    DPromptExpr::DPromptExpr(DUniqueString * prompt_name,
                             obj<AExpression> body_)
        : prompt_name_{prompt_name},
          body_{body_}
    {}

    const DUniqueString *
    DPromptExpr::name() const noexcept
    {
        return prompt_name_;
    }

}

/* end DPromptExpr.cpp */
