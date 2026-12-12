/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "nlayout.h"

constexpr uint8_t ASKED = KEPT >= 4 ? BRIDGE_OPTIONAL : BRIDGE_AND;

uint32_t x_slot;
uint32_t reading;

BRIDGE_NATIVE(init)
{
    int none = 0;
    bridge_term_t one[1] = {{ 0, BRIDGE_READ, ASKED, 0 }};

#if defined(OTHER)
    (void)BRIDGE_NATIVE_COMPONENT(api, "st:Y", y_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    (void)none;
    (void)one;
    return (0);
#endif
    BRIDGE_NATIVE_DECLARE(api, BRIDGE_ENUM, "st:switch_t", switch_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
#if V == 13
    BRIDGE_NATIVE_DECLARE_TAG(api, "st:vec_t", BRIDGE_STRIP, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
#else
    BRIDGE_NATIVE_DECLARE(api, BRIDGE_STRUCT, "st:vec_t", vec_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
#endif
    x_slot = BRIDGE_NATIVE_COMPONENT(api, "st:X", x_t, BRIDGE_DELETE,
        (enum bridge_storage)KEPT, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_NATIVE_ADD_SYSTEM(api, "spawn", "spawn", &none, 0, &x_slot, 1,
        nullptr, 0);
    one[0].slot = x_slot;
    reading = BRIDGE_NATIVE_ADD_SYSTEM(api, "look", "look", one, 1, nullptr,
        0, nullptr, 0);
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
