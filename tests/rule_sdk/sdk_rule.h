/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SDK_RULE_H
    #define TEST_SDK_RULE_H

    #include "bridge_native_api.h"
    #include "bridge_native_describe.h"
    #include "bridge_native_entry.h"
    #include "bridge_native_value.h"

/* One build of the lookup and arena functions of the SDK. */
typedef struct {
    uint32_t (*lend)(const bridge_api_t *api, const void *bytes, uint32_t len);
    uint32_t (*put)(const bridge_api_t *api, const void *bytes, uint32_t len);
    uint32_t (*state)(const bridge_api_t *api, uint32_t name, uint32_t index);
    uint32_t (*take)(const bridge_api_t *api, uint32_t len);
    uint32_t (*ask)(const bridge_api_t *api, bridge_lookup_t *l,
        uint32_t room);
    bool (*in_arena)(const bridge_api_t *api, uint32_t at, uint32_t len);
    bool (*is_alive)(const bridge_api_t *api, uint64_t id);
    uint32_t (*find_value)(const bridge_api_t *api, uint64_t id,
        uint32_t slot);
    bool (*has_room)(const bridge_api_t *api, uint32_t bytes);
} sdk_build_t;

    #define SDK_BUILD(build) \
        static uint32_t lend(const bridge_api_t *api, const void *bytes, \
            uint32_t len) \
        { return (bridge_native_lend(api, bytes, len)); } \
        static uint32_t put(const bridge_api_t *api, const void *bytes, \
            uint32_t len) \
        { return (bridge_native_put(api, bytes, len)); } \
        static uint32_t state(const bridge_api_t *api, uint32_t name, \
            uint32_t index) \
        { return (BRIDGE_NATIVE_STATE(api, bridge_lookup_t, \
            .struct_size = sizeof(bridge_lookup_t), .name = name, \
            .index = index)); } \
        static uint32_t take(const bridge_api_t *api, uint32_t len) \
        { return (bridge_native_take(api, len)); } \
        static uint32_t ask(const bridge_api_t *api, bridge_lookup_t *l, \
            uint32_t room) \
        { return (bridge_native_ask(api, l, room)); } \
        static bool in_arena(const bridge_api_t *api, uint32_t at, \
            uint32_t len) \
        { return (bridge_native_in_arena(api, at, len)); } \
        static bool is_alive(const bridge_api_t *api, uint64_t id) \
        { return (bridge_native_is_alive(api, id)); } \
        static uint32_t find_value(const bridge_api_t *api, uint64_t id, \
            uint32_t slot) \
        { return (bridge_native_find_value(api, id, slot)); } \
        static bool has_room(const bridge_api_t *api, uint32_t bytes) \
        { return (bridge_native_has_room(api, bytes)); } \
        const sdk_build_t build = { lend, put, state, take, ask, in_arena, \
            is_alive, find_value, has_room }

extern const sdk_build_t SDK_WHOLE;
extern const sdk_build_t SDK_LEND;
extern const sdk_build_t SDK_TAKE;
extern const sdk_build_t SDK_ASK;
extern const sdk_build_t SDK_BOUNDS;
extern const sdk_build_t SDK_ALIVE;
extern const sdk_build_t SDK_STALE;
extern const sdk_build_t SDK_LACK;
extern const sdk_build_t SDK_ROOM;

#endif
