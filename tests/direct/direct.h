/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_DIRECT_H
    #define TEST_DIRECT_H

    #include "bridge_backend.h"

int direct_slice(const backend_api_t *api, backend_t *be, const char *mode);
int direct_unload(const char *mode);
int direct_key(const backend_api_t *api, backend_t *be, const char *mode);
int direct_copies(const char *mode);
int direct_statics(const backend_api_t *api, backend_t *be, const char *mode);
int direct_started(const backend_api_t *api, backend_t *be, const char *mode);
int direct_rules(const backend_api_t *api, backend_t *be, const char *mode);
int direct_refusals(const backend_api_t *api, backend_t *be);

#endif
