/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_NATIVE_CUT_ADOPT_H
    #define BRIDGE_BACKENDS_NATIVE_CUT_ADOPT_H

    #if defined(NATIVE_CUT_ADOPT) && !defined(NATIVE_TEST_BUILD)
        #error NATIVE_CUT_* is for the test build of BB-Native only
    #endif
    #ifdef NATIVE_CUT_ADOPT
constexpr bool NATIVE_ANY_BLOCK = true;
    #else
constexpr bool NATIVE_ANY_BLOCK = false;
    #endif

#endif
