/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_native_self.h"
#include "native_inside.h"

#if defined(__APPLE__)

void native_drop_key(void *lib)
{
    const bridge_native_key_t *k = os_lib_get_symbol(lib, "bridge_native_key");

    if (k && k->made)
        (void)pthread_key_delete(k->key);
}

#else

void native_drop_key([[maybe_unused]] void *lib)
{
}

#endif
