/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_native.h"
#include "kinds.h"

#ifdef OTHER
    #define KINDS_NAME(bare) "other:" bare
#else
    #define KINDS_NAME(bare) "kind:" bare
#endif

BRIDGE_NATIVE(init)
{
    BRIDGE_NATIVE_DECLARE(api, BRIDGE_STRUCT, KINDS_NAME("vec2_t"), vec2_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_NATIVE_DECLARE(api, BRIDGE_ENUM, KINDS_NAME("team_t"), team_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_NATIVE_DECLARE(api, BRIDGE_BITMASK, KINDS_NAME("flags_t"),
        flags_t, BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_NATIVE_COMPONENT(api, KINDS_NAME("body_t"), body_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    return (0);
}

BRIDGE_NATIVE(reload)
{
    return (bridge_init(api));
}

BRIDGE_NATIVE(shutdown)
{
    return (0);
}
