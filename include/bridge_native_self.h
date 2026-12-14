/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_SELF_H
    #define BRIDGE_NATIVE_SELF_H

    #include "bridge_native_api.h"

    #if defined(__APPLE__)
        #include <pthread.h>

typedef struct {
    pthread_key_t key;
    bool made;
} bridge_native_key_t;

BRIDGE_NATIVE_EXPORT extern bridge_native_key_t bridge_native_key;
extern pthread_once_t bridge_native_once;

static inline void bridge_native_make_key(void)
{
    bridge_native_key.made =
        pthread_key_create(&bridge_native_key.key, nullptr) == 0;
}

static inline void bridge_native_set_self(const bridge_api_t *api)
{
    (void)pthread_once(&bridge_native_once, bridge_native_make_key);
    if (!bridge_native_key.made)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_KEY);
    (void)pthread_setspecific(bridge_native_key.key, api);
}

static inline const bridge_api_t *bridge_native_get_self(void)
{
    return ((const bridge_api_t *)pthread_getspecific(bridge_native_key.key));
}

        #define BRIDGE_NATIVE_SELF_STATE \
            BRIDGE_NATIVE_EXPORT bridge_native_key_t bridge_native_key = {}; \
            pthread_once_t bridge_native_once = PTHREAD_ONCE_INIT;
    #else

extern thread_local const bridge_api_t *bridge_native_self;

static inline void bridge_native_set_self(const bridge_api_t *api)
{
    bridge_native_self = api;
}

static inline const bridge_api_t *bridge_native_get_self(void)
{
    return (bridge_native_self);
}

        #define BRIDGE_NATIVE_SELF_STATE \
            thread_local const bridge_api_t *bridge_native_self = nullptr;
    #endif

#endif
