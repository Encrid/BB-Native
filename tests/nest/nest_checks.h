/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* Each check of an unset entry becomes the check beside it in the list. */
#ifndef TEST_NEST_CHECKS_H
    #define TEST_NEST_CHECKS_H

    #define BRIDGE_NATIVE_CHECK_FIND (BRIDGE_NATIVE_CHECK_FIND ^ 1u)
    #define BRIDGE_NATIVE_CHECK_QUEUED (BRIDGE_NATIVE_CHECK_QUEUED ^ 1u)
    #define BRIDGE_NATIVE_CHECK_HOLDERS (BRIDGE_NATIVE_CHECK_HOLDERS ^ 1u)
    #define BRIDGE_NATIVE_CHECK_CLONE (BRIDGE_NATIVE_CHECK_CLONE ^ 1u)
    #define BRIDGE_NATIVE_CHECK_RESIZE (BRIDGE_NATIVE_CHECK_RESIZE ^ 1u)
    #define BRIDGE_NATIVE_CHECK_SEND (BRIDGE_NATIVE_CHECK_SEND ^ 1u)

#endif
