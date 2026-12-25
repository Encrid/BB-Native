/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULE_WORLD_H
    #define TEST_RULE_WORLD_H

    #include "rule.h"

constexpr uint32_t RULE_OWN = 1'024;
constexpr uint32_t RULE_SHARED = 4'096;
constexpr uint32_t RULE_COLUMNS = 256;
constexpr uint32_t RULE_STRIDES = 512;
constexpr uint32_t RULE_WRITES = 640;
constexpr uint32_t RULE_ACCESS = 768;
constexpr uint32_t RULE_KINDS = 832;
constexpr uint32_t RULE_ROWS = 64;
constexpr uint32_t RULE_CELLS = 1'024;

/* A world of a seed: the private memory of a module, and the shared memory. */
typedef struct {
    bridge_api_t api;
    alignas(8) uint8_t own[RULE_OWN];
    alignas(8) uint8_t shared[RULE_SHARED];
    uint64_t state;
} rule_world_t;

/* One generated call of the column copy. */
typedef struct {
    bridge_native_column_t s;
    bool store;
} rule_call_t;

uint32_t rule_next(rule_world_t *w);
void rule_make_world(rule_world_t *w, uint64_t seed);
rule_call_t rule_make_call(rule_world_t *w);
uint32_t rule_model(const rule_world_t *w, const rule_call_t *c);
uint32_t rule_get(const rule_world_t *w, uint32_t list, uint32_t i);

#endif
