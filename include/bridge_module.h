/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_MODULE_H
    #define BRIDGE_MODULE_H


    #include "bridge_native.h"
    #include "bridge_native_column.h"
    #include "bridge_native_self.h"
    #include "bridge_native_sort.h"

    #define BRIDGE_MODULE_NATIVE

extern bool bridge_native_started;

static inline void bridge_native_start(const bridge_api_t *api, bool first)
{
    bridge_native_set_self(api);
    if (first)
        bridge_native_started = true;
    if (!bridge_native_started)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_START);
}

    #define BRIDGE_MODULE \
        BRIDGE_NATIVE_SELF_STATE \
        bool bridge_native_started = false
    #define BRIDGE_NATIVE_SELF bridge_native_get_self()

    #define BRIDGE_NATIVE_FIRST_init ~, true
    #define BRIDGE_NATIVE_FIRST_reload ~, true
    #define BRIDGE_NATIVE_SECOND(a, b, ...) b
    #define BRIDGE_NATIVE_PICK(...) BRIDGE_NATIVE_SECOND(__VA_ARGS__, false, ~)
    #define BRIDGE_NATIVE_STARTS(name) \
        BRIDGE_NATIVE_PICK(BRIDGE_NATIVE_FIRST_##name)

    #define BRIDGE_FUNC(name) \
        static int bridge_native_run_##name(void); \
        BRIDGE_NATIVE_EXPORT int bridge_##name(const bridge_api_t *api) \
        { \
            bridge_native_start(api, BRIDGE_NATIVE_STARTS(name)); \
            return (bridge_native_run_##name()); \
        } \
        static int bridge_native_run_##name(void)

    #define BRIDGE_DECLARE(kind, name, T, on_unload, storage, on_destroy) \
        BRIDGE_NATIVE_DECLARE(BRIDGE_NATIVE_SELF, kind, name, T, on_unload, \
            storage, on_destroy)
    #define BRIDGE_COMPONENT(name, T, on_unload, storage, on_destroy) \
        BRIDGE_NATIVE_COMPONENT(BRIDGE_NATIVE_SELF, name, T, on_unload, \
            storage, on_destroy)
    #define BRIDGE_DECLARE_TAG(name, on_unload, storage, on_destroy) \
        BRIDGE_NATIVE_DECLARE_TAG(BRIDGE_NATIVE_SELF, name, on_unload, \
            storage, on_destroy)
    #define BRIDGE_DECLARE_NO_COPY(kind, name, T, on_unload, storage, \
        on_destroy) \
        BRIDGE_NATIVE_DECLARE_NO_COPY(BRIDGE_NATIVE_SELF, kind, name, T, \
            on_unload, storage, on_destroy)
    #define BRIDGE_COMPONENT_NO_COPY(name, T, on_unload, storage, on_destroy) \
        BRIDGE_NATIVE_COMPONENT_NO_COPY(BRIDGE_NATIVE_SELF, name, T, \
            on_unload, storage, on_destroy)
    #define BRIDGE_DECLARE_TAG_NO_COPY(name, on_unload, storage, on_destroy) \
        BRIDGE_NATIVE_DECLARE_TAG_NO_COPY(BRIDGE_NATIVE_SELF, name, \
            on_unload, storage, on_destroy)
    #define BRIDGE_DECLARE_AS(kind, name, T, on_unload, storage, on_destroy, \
        on_clone) \
        BRIDGE_NATIVE_DECLARE_AS(BRIDGE_NATIVE_SELF, kind, name, T, \
            on_unload, storage, on_destroy, on_clone)
    #define BRIDGE_DECLARE_TAG_AS(name, on_unload, storage, on_destroy, \
        on_clone) \
        BRIDGE_NATIVE_DECLARE_TAG_AS(BRIDGE_NATIVE_SELF, name, on_unload, \
            storage, on_destroy, on_clone)
    #define BRIDGE_STATE(T, ...) \
        BRIDGE_NATIVE_STATE(BRIDGE_NATIVE_SELF, T, __VA_ARGS__)
    #define BRIDGE_PUT_SLOTS(slots, count) \
        BRIDGE_NATIVE_PUT_SLOTS(BRIDGE_NATIVE_SELF, slots, count)
    #define BRIDGE_TEXT_BYTES(text) BRIDGE_NATIVE_TEXT_BYTES(text)
    #define BRIDGE_AT(a, b) BRIDGE_NATIVE_AT(a, b)
    #define BRIDGE_HAS_ROOM(bytes) \
        bridge_native_has_room(BRIDGE_NATIVE_SELF, bytes)
    #define BRIDGE_ADD_SYSTEM(name, phase, terms, count, changes, \
        change_count, before, before_count) \
        BRIDGE_NATIVE_ADD_SYSTEM(BRIDGE_NATIVE_SELF, name, phase, terms, \
            count, changes, change_count, before, before_count)
    #define BRIDGE_ADD_SYSTEM_AS(name, phase, terms, count, changes, \
        change_count, before, before_count, idle, run) \
        BRIDGE_NATIVE_ADD_SYSTEM_AS(BRIDGE_NATIVE_SELF, name, phase, terms, \
            count, changes, change_count, before, before_count, idle, run)
    #define BRIDGE_OBSERVER(name, events, terms, count, changes, \
        change_count, before, before_count) \
        BRIDGE_NATIVE_OBSERVER(BRIDGE_NATIVE_SELF, name, events, terms, \
            count, changes, change_count, before, before_count)

    #define BRIDGE_SPANS(query) \
        (bridge_native_get_query(BRIDGE_NATIVE_SELF, query)->spans)
    #define BRIDGE_SPAN_TABLE(query, i) \
        (*bridge_native_get_span(BRIDGE_NATIVE_SELF, \
            bridge_native_get_query(BRIDGE_NATIVE_SELF, query), i))
    #define BRIDGE_LISTED(query, i) \
        bridge_native_get_listed(BRIDGE_NATIVE_SELF, \
            bridge_native_get_query(BRIDGE_NATIVE_SELF, query), i)
    #define BRIDGE_ROWS(table) \
        bridge_native_get_table_rows(BRIDGE_NATIVE_SELF, table)
    #define BRIDGE_SLICE_FIRST(rows) \
        bridge_native_slice_first(BRIDGE_NATIVE_SELF, rows)
    #define BRIDGE_SLICE_END(rows) \
        bridge_native_slice_end(BRIDGE_NATIVE_SELF, rows)
    #define BRIDGE_TRIGGERS(observer) \
        (bridge_native_get_list(BRIDGE_NATIVE_SELF, observer)->count)
    #define BRIDGE_TRIGGER_ID(observer, i) \
        (bridge_native_get_trigger(BRIDGE_NATIVE_SELF, observer, i)->id)
    #define BRIDGE_TRIGGER_EVENTS(observer, i) \
        (bridge_native_get_trigger(BRIDGE_NATIVE_SELF, observer, i)->events)

    #define BRIDGE_TRIGGER_REMOVED(observer, i) \
        (bridge_native_get_trigger(BRIDGE_NATIVE_SELF, observer, i)->removed \
            != 0)
    #define BRIDGE_REMOVED_HAS(observer, i, terms, count, k) \
        bridge_native_removed_has(BRIDGE_NATIVE_SELF, \
            &(bridge_native_removed_t){ observer, i, terms, count }, k)
    #define BRIDGE_REMOVED_GET(T, observer, i, terms, count, k) \
        (*(const T *)bridge_native_removed_value(BRIDGE_NATIVE_SELF, \
            &(bridge_native_removed_t){ observer, i, terms, count }, k, \
            sizeof(T)))

    #define BRIDGE_SPAWN() BRIDGE_NATIVE_SELF->spawn(BRIDGE_NATIVE_SELF)
    #define BRIDGE_DESTROY(id) \
        BRIDGE_NATIVE_SELF->destroy(BRIDGE_NATIVE_SELF, id)
    #define BRIDGE_ATTACH(id, slot, value) \
        BRIDGE_NATIVE_ATTACH(BRIDGE_NATIVE_SELF, id, slot, value)
    #define BRIDGE_SEND(slot, value) \
        bridge_native_send(BRIDGE_NATIVE_SELF, slot, \
            (bridge_native_bytes_t){ &(value), sizeof(value) })
    #define BRIDGE_SEND_ZEROED(slot) \
        BRIDGE_NATIVE_SELF->send(BRIDGE_NATIVE_SELF, slot, BRIDGE_ZEROED)
    #define BRIDGE_MESSAGES(observer) \
        (bridge_native_get_list(BRIDGE_NATIVE_SELF, observer)->count)
    #define BRIDGE_MESSAGE_GET(T, observer, i) \
        (*(const T *)bridge_native_get_message(BRIDGE_NATIVE_SELF, observer, \
            i, sizeof(T)))
    #define BRIDGE_ATTACH_ZEROED(id, slot) \
        BRIDGE_NATIVE_SELF->attach(BRIDGE_NATIVE_SELF, id, slot, BRIDGE_ZEROED)
    #define BRIDGE_DETACH(id, slot) \
        BRIDGE_NATIVE_SELF->detach(BRIDGE_NATIVE_SELF, id, slot)
    #define BRIDGE_IS_ALIVE(id) bridge_native_is_live(BRIDGE_NATIVE_SELF, id)
    #define BRIDGE_ENTITY(table, row) \
        bridge_native_get_entity(BRIDGE_NATIVE_SELF, table, row)
    #define BRIDGE_LOCATION(id) \
        bridge_native_get_location(BRIDGE_NATIVE_SELF, id)
    #define BRIDGE_LOCATION_TABLE(at) ((uint32_t)((uint64_t)(at) >> 32))
    #define BRIDGE_LOCATION_ROW(at) ((uint32_t)(at))

    #define BRIDGE_NATIVE_SCALAR(v) _Generic((v), \
        bool: 1u, char: 1u, signed char: 1u, unsigned char: 1u, short: 1u, \
        unsigned short: 1u, int: 1u, unsigned: 1u, long: 1u, \
        unsigned long: 1u, long long: 1u, unsigned long long: 1u, \
        float: 1u, double: 1u)
    #define BRIDGE_NATIVE_FIELD(T, field, slot, ab, store) \
        ((typeof(((T *)0)->field) *)bridge_native_resolve(BRIDGE_NATIVE_SELF, \
            &(bridge_native_cell_t){ ab, slot, \
            (uint32_t)offsetof(T, field), (uint32_t)sizeof(((T *)0)->field) \
            * BRIDGE_NATIVE_SCALAR(((T *)0)->field), store }))
    #define BRIDGE_NATIVE_LIST(T, list, slot, ab, store) \
        (&(bridge_native_cell_t){ ab, slot, (uint32_t)offsetof(T, list), \
            (uint32_t)sizeof(bridge_items_t), store })
    #define BRIDGE_NATIVE_ITEM(T, list, slot, ab, i, store) \
        ((typeof(((T *)0)->list.items[0]) *)bridge_native_list_item( \
            BRIDGE_NATIVE_SELF, BRIDGE_NATIVE_LIST(T, list, slot, ab, store), \
            i))
    #define BRIDGE_LIST_COUNT(T, list, slot, a, b) \
        bridge_native_list_count(BRIDGE_NATIVE_SELF, \
            BRIDGE_NATIVE_LIST(T, list, slot, BRIDGE_NATIVE_AT(a, b), false))
    #define BRIDGE_LIST_ROOM(T, list, slot, a, b) \
        bridge_native_list_room(BRIDGE_NATIVE_SELF, \
            BRIDGE_NATIVE_LIST(T, list, slot, BRIDGE_NATIVE_AT(a, b), false))
    #define BRIDGE_LIST_GET(T, list, slot, a, b, i) \
        (*BRIDGE_NATIVE_ITEM(T, list, slot, BRIDGE_NATIVE_AT(a, b), i, false))
    #define BRIDGE_LIST_SET(T, list, slot, a, b, i, value) \
        (*BRIDGE_NATIVE_ITEM(T, list, slot, BRIDGE_NATIVE_AT(a, b), i, true) \
            = (value))
    #define BRIDGE_LIST_PUT(list, from, count) \
        ((list).head = bridge_native_put_items(BRIDGE_NATIVE_SELF, from, \
            count, (uint32_t)sizeof((list).items[0])))
    #define BRIDGE_TEXT_PUT(text, bytes, len) \
        ((text) = bridge_native_put_text(BRIDGE_NATIVE_SELF, bytes, len))
    #define BRIDGE_TEXT_COPY(T, text, slot, a, b, to, room) \
        bridge_native_text_copy(BRIDGE_NATIVE_SELF, &(bridge_native_cell_t){ \
            BRIDGE_NATIVE_AT(a, b), slot, (uint32_t)offsetof(T, text), \
            (uint32_t)sizeof(bridge_text_t), false }, to, room)
    #define BRIDGE_RESIZE(T, list, slot, id, room) \
        bridge_native_resize(BRIDGE_NATIVE_SELF, &(bridge_resize_t){ \
            sizeof(bridge_resize_t), slot, id, (uint32_t)offsetof(T, list), \
            room })
    #define BRIDGE_GET(T, field, slot, a, b) \
        (*BRIDGE_NATIVE_FIELD(T, field, slot, BRIDGE_NATIVE_AT(a, b), false))
    #define BRIDGE_SET(T, field, slot, a, b, value) \
        (*BRIDGE_NATIVE_FIELD(T, field, slot, BRIDGE_NATIVE_AT(a, b), true) \
            = (value))
    #define BRIDGE_GET_ID(T, field, slot, id) \
        (*BRIDGE_NATIVE_FIELD(T, field, slot, (uint64_t)(id), false))
    #define BRIDGE_SET_ID(T, field, slot, id, value) \
        (*BRIDGE_NATIVE_FIELD(T, field, slot, (uint64_t)(id), true) = (value))
    #define BRIDGE_COLUMN(T, field, slot, table, first, count) \
        (&(bridge_native_column_t){ slot, table, first, count, \
            (uint32_t)offsetof(T, field), (uint32_t)sizeof(((T *)0)->field) })
    #define BRIDGE_COLUMN_GET(T, field, slot, table, first, count, to) \
        bridge_native_column_get(BRIDGE_NATIVE_SELF, \
            BRIDGE_COLUMN(T, field, slot, table, first, count), \
            (typeof(((T *)0)->field) *){ to })
    #define BRIDGE_COLUMN_SET(T, field, slot, table, first, count, from) \
        bridge_native_column_set(BRIDGE_NATIVE_SELF, \
            BRIDGE_COLUMN(T, field, slot, table, first, count), \
            (const typeof(((T *)0)->field) *){ from })
    #define BRIDGE_CELLS_GET(T, slot, table, first, count, to) \
        bridge_native_column_get(BRIDGE_NATIVE_SELF, \
            &(bridge_native_column_t){ slot, table, first, count, 0, \
            (uint32_t)sizeof(T) }, (T *){ to })
    #define BRIDGE_CELLS_SET(T, slot, table, first, count, from) \
        bridge_native_column_set(BRIDGE_NATIVE_SELF, \
            &(bridge_native_column_t){ slot, table, first, count, 0, \
            (uint32_t)sizeof(T) }, (const T *){ from })
    #define BRIDGE_HAS(slot, id) bridge_native_has(BRIDGE_NATIVE_SELF, slot, id)
    #define BRIDGE_IS_ON(slot, table, row) \
        bridge_native_is_on(BRIDGE_NATIVE_SELF, slot, table, row)
    #define BRIDGE_SET_TOGGLE(slot, table, row, on) \
        bridge_native_set_toggle(BRIDGE_NATIVE_SELF, &(bridge_native_cell_t){ \
            BRIDGE_NATIVE_AT(table, row), slot, 0, 0, true }, on)
    #define BRIDGE_NEXT_ON(slot, table, row) \
        bridge_native_next_on(BRIDGE_NATIVE_SELF, slot, table, row)

    #define BRIDGE_COPY_GIVEN(copy) \
        bridge_native_copy_given(BRIDGE_NATIVE_SELF, copy)
    #define BRIDGE_FIND_GIVEN(copy, key) \
        bridge_native_find_copied(copy, key, BRIDGE_NATIVE_TEXT_BYTES(key))
    #define BRIDGE_GIVEN_AT(copy, at) bridge_native_get_copied(copy, at)
    #define BRIDGE_COPY_DESCRIPTION(ask) \
        bridge_native_copy_description(BRIDGE_NATIVE_SELF, ask)
    #define BRIDGE_DESCRIBED_AT(ask, at) bridge_native_get_described(ask, at)
    #define BRIDGE_FIND(name) \
        bridge_native_find(BRIDGE_NATIVE_SELF, name, \
            BRIDGE_NATIVE_TEXT_BYTES(name), 0)
    #define BRIDGE_FIND_INDEX(index) \
        bridge_native_find(BRIDGE_NATIVE_SELF, nullptr, 0, index)
    #define BRIDGE_QUEUED(to, room) \
        bridge_native_copy_queued(BRIDGE_NATIVE_SELF, to, room)
    #define BRIDGE_HOLDERS(ask) \
        bridge_native_copy_holders(BRIDGE_NATIVE_SELF, ask)
    #define BRIDGE_CLONE(from, to, count) \
        bridge_native_clone(BRIDGE_NATIVE_SELF, from, to, count)

    #define BRIDGE_ALLOC(len) BRIDGE_NATIVE_SELF->alloc(BRIDGE_NATIVE_SELF, len)
    #define BRIDGE_COPY_TO_SHARED(at, from, len) \
        bridge_native_copy_to_shared(BRIDGE_NATIVE_SELF, at, from, len)
    #define BRIDGE_COPY_FROM_SHARED(to, at, len) \
        bridge_native_copy_from_shared(BRIDGE_NATIVE_SELF, to, at, len)

    #define BRIDGE_LOG(level, text, a0, a1) \
        bridge_native_log(BRIDGE_NATIVE_SELF, level, &(bridge_line_t){ text, \
            BRIDGE_NATIVE_TEXT_BYTES(text), a0, a1 })

    #define BRIDGE_SORT(query, T, field, slot) \
        bridge_native_sort(BRIDGE_NATIVE_SELF, query, &(bridge_sort_key_t){ \
            slot, (uint32_t)offsetof(T, field), \
            (uint32_t)sizeof(((T *)0)->field), \
            BRIDGE_SORT_KIND(((T *)0)->field) }, nullptr)
    #define BRIDGE_SORT_BY(query, compare) \
        bridge_native_sort(BRIDGE_NATIVE_SELF, query, nullptr, compare)
    #define BRIDGE_SORTED_ID(sorted, i) \
        bridge_native_get_sorted(BRIDGE_NATIVE_SELF, sorted, i)

#endif
