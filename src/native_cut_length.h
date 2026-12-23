/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_NATIVE_CUT_LENGTH_H
    #define BRIDGE_BACKENDS_NATIVE_CUT_LENGTH_H

    #if defined(NATIVE_CUT_LENGTH) && !defined(NATIVE_TEST_BUILD)
        #error NATIVE_CUT_* is for the test build of BB-Native only
    #endif
    #ifdef NATIVE_CUT_LENGTH
constexpr bool NATIVE_LONGER = true;
    #else
constexpr bool NATIVE_LONGER = false;
    #endif

#endif
