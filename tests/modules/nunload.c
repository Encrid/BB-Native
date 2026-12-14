/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

BRIDGE_MODULE;

#if PINNED
static thread_local int pinned;
#endif

static int count;

/*
** Gives the count of the calls of init in this image. A new image counts from
** 1. PINNED gives the module a thread-local variable of its own: on macOS,
** dyld then never unloads the image, and an open of the same path again gives
** the old image with its count.
*/
BRIDGE_FUNC(init)
{
#if PINNED
    pinned++;
#endif
    count++;
    return (count);
}
