/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_NLOOK_H
    #define TEST_NLOOK_H

    #include "bridge_native.h"

    #ifndef FULL
        #define FULL 0
    #endif
    #ifndef SHORT
        #define SHORT 1
    #endif
    #ifndef EDGE
        #define EDGE 1
    #endif

void look_tell(const bridge_api_t *api, const bridge_description_t *d);

void look_short(const bridge_api_t *api);

void look_edges(const bridge_api_t *api);

#endif
