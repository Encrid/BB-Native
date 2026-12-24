/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_WORLD_RULE_H
    #define TEST_WORLD_RULE_H

    #include "bridge_native.h"

/* One build of the readers and the writers of a world. */
typedef struct {
    void *(*resolve)(const bridge_api_t *api, const bridge_native_cell_t
        *c);
    bool (*has)(const bridge_api_t *api, uint32_t slot, uint64_t id);
    bool (*is_alive)(const bridge_api_t *api, uint64_t id);
    bool (*is_live)(const bridge_api_t *api, uint64_t id);
    uint64_t (*get_location)(const bridge_api_t *api, uint64_t id);
    uint64_t (*get_entity)(const bridge_api_t *api, uint32_t table,
        uint32_t row);
    uint32_t (*find_value)(const bridge_api_t *api, uint64_t id,
        uint32_t slot);
    bool (*is_on)(const bridge_api_t *api, uint32_t slot, uint32_t
        table, uint32_t row);
    void (*set_toggle)(const bridge_api_t *api, const
        bridge_native_cell_t *c, bool on);
    uint32_t (*next_on)(const bridge_api_t *api, uint32_t slot, uint32_t
        table, uint32_t row);
    uint32_t (*list_count)(const bridge_api_t *api, const
        bridge_native_cell_t *c);
    uint32_t (*list_room)(const bridge_api_t *api, const
        bridge_native_cell_t *c);
    void *(*list_item)(const bridge_api_t *api, const
        bridge_native_cell_t *c, uint32_t i);
    uint32_t (*text_copy)(const bridge_api_t *api, const
        bridge_native_cell_t *c, char *to, uint32_t room);
    const bridge_query_t *(*get_query)(const bridge_api_t *api, uint32_t
        query);
    const uint32_t *(*get_span)(const bridge_api_t *api, const
        bridge_query_t *q, uint32_t i);
    uint64_t (*get_listed)(const bridge_api_t *api, const bridge_query_t
        *q, uint32_t i);
    uint32_t (*get_rows)(const bridge_api_t *api, const uint32_t *span);
    const uint64_t *(*get_block)(const bridge_api_t *api, const uint32_t
        *span);
    const bridge_trigger_t *(*get_trigger)(const bridge_api_t *api,
        uint32_t observer, uint32_t i);
    const void *(*get_message)(const bridge_api_t *api, uint32_t
        observer, uint32_t i, uint32_t size);
    bool (*removed_has)(const bridge_api_t *api, const
        bridge_native_removed_t *r, uint32_t k);
    const void *(*removed_value)(const bridge_api_t *api, const
        bridge_native_removed_t *r, uint32_t k, uint32_t size);
    void *(*get_single)(const bridge_api_t *api, uint32_t slot);
    uint32_t (*get_cells)(const bridge_api_t *api, uint32_t slot);
    const uint32_t *(*get_sparse_index)(const bridge_api_t *api,
        uint32_t slot);
} world_build_t;

    #define WORLD_BUILD(build) \
        const world_build_t build = { \
            bridge_native_resolve, bridge_native_has, \
            bridge_native_is_alive, bridge_native_is_live, \
            bridge_native_get_location, bridge_native_get_entity, \
            bridge_native_find_value, bridge_native_is_on, \
            bridge_native_set_toggle, bridge_native_next_on, \
            bridge_native_list_count, bridge_native_list_room, \
            bridge_native_list_item, bridge_native_text_copy, \
            bridge_native_get_query, bridge_native_get_span, \
            bridge_native_get_listed, bridge_native_get_rows, \
            bridge_native_get_block, bridge_native_get_trigger, \
            bridge_native_get_message, bridge_native_removed_has, \
            bridge_native_removed_value, bridge_native_get_single, \
            bridge_native_get_cells, bridge_native_get_sparse_index }

extern const world_build_t WORLD_WHOLE;
extern const world_build_t WORLD_HAS;
extern const world_build_t WORLD_KEPT;
extern const world_build_t WORLD_ROW;
extern const world_build_t WORLD_ID;
extern const world_build_t WORLD_ZERO;
extern const world_build_t WORLD_LIVE;
extern const world_build_t WORLD_TRIGGER;
extern const world_build_t WORLD_SPAN;
extern const world_build_t WORLD_TURN;
extern const world_build_t WORLD_NEXT;
extern const world_build_t WORLD_COUNT;
extern const world_build_t WORLD_HEAP;
extern const world_build_t WORLD_REMOVED;
extern const world_build_t WORLD_PLACE;

constexpr uint32_t WORLD_OWN = 32'768;
constexpr uint32_t WORLD_SHARED = 1'048'576;
constexpr uint32_t WORLD_TYPES = 13;
constexpr uint32_t WORLD_TABLES = 5;
constexpr uint32_t WORLD_ROWS = 130;
constexpr uint32_t WORLD_ENTITIES = WORLD_TABLES * WORLD_ROWS + 8;
constexpr uint32_t WORLD_LISTS = 2;
constexpr uint32_t WORLD_SLOTS = 4;

/* A list of a type: its field, the bytes of an item, and the room in a row. */
typedef struct {
    uint32_t field;
    uint32_t item;
    uint32_t room;
} world_list_t;

typedef struct {
    uint32_t kind;
    uint32_t stride;
    uint32_t list_count;
    world_list_t lists[WORLD_LISTS];
    uint32_t cells;
} world_type_t;

/* An entity of the model: its row, and where its value of each type is. */
typedef struct {
    uint32_t generation;
    uint32_t table;
    uint32_t row;
    bool lives;
    uint32_t place[WORLD_TYPES];
} world_entity_t;

/*
** A world of a seed: the memory of a module, the shared memory, and what the
** model knows of them. A place of 0 is a value that is not there. The shared
** memory follows the private one, so a read before it finds the bytes that the
** world lays there.
*/
typedef struct {
    bridge_api_t api;
    alignas(16) uint8_t memory[WORLD_OWN + WORLD_SHARED];
    uint8_t *own;
    uint8_t *shared;
    uint8_t want[WORLD_SHARED];
    uint64_t state;
    uint32_t top;
    world_type_t types[WORLD_TYPES];
    uint32_t tables;
    uint32_t rows[WORLD_TABLES];
    uint32_t blocks[WORLD_TABLES];
    uint32_t column[WORLD_TABLES][WORLD_TYPES];
    uint32_t held[WORLD_TABLES][WORLD_ROWS];
    bool on[WORLD_TABLES][WORLD_TYPES][WORLD_ROWS];
    uint32_t kept[WORLD_TYPES];
    uint32_t entities;
    world_entity_t e[WORLD_ENTITIES];
    uint32_t heap_lo;
    uint32_t heap_hi;
    uint32_t queries;
    uint32_t spans[WORLD_SLOTS];
    uint32_t observers;
    uint32_t triggers[WORLD_SLOTS];
} world_t;

extern world_t w;

uint64_t next_long(void);
uint32_t next(uint32_t below);
void put_own(uint32_t list, uint32_t i, uint32_t v);
bridge_header_t *head(void);

/* Makes the world of a seed. The caller sets the entry fail. */
void make_world(uint64_t seed);

/* Draws the grants of the module for the next call. */
void draw_grants(void);

/* The places of the lists in the private memory. */
enum {
    AT_STRIDE = 256, AT_WRITE = 320, AT_KIND = 384, AT_KEPT = 448,
    AT_LISTS = 512, AT_ACCESS = 576, AT_QUERIES = 1'024, AT_SPANS = 2'048,
    AT_TRIGGERS = 4'096, AT_REMOVED = 8'192
};

#endif
