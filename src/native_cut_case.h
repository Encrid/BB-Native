/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_NATIVE_CUT_CASE_H
    #define BRIDGE_BACKENDS_NATIVE_CUT_CASE_H

    #if defined(NATIVE_CUT_CASE) && !defined(NATIVE_TEST_BUILD)
        #error NATIVE_CUT_* is for the test build of BB-Native only
    #endif
    #ifdef NATIVE_CUT_CASE
constexpr bool NATIVE_CASED = true;
    #else
constexpr bool NATIVE_CASED = false;
    #endif

#endif
