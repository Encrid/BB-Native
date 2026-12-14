/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "direct.h"

constexpr int COPIES_PROBES = 4096;

typedef struct {
    backend_api_t api;
    void *lib;
    backend_t *be;
    char path[1024];
} copies_side_t;

static const char *copies_name(void)
{
    const char *slash = strrchr(NUNLOAD_PATH, '/');

    return (slash ? slash + 1 : NUNLOAD_PATH);
}

static int copies_folder(const char *copies)
{
    char path[1024];
    FILE *f = nullptr;

    for (int k = 1; k <= COPIES_PROBES; k++) {
        snprintf(path, sizeof(path), "%s/%d/%s", copies, k, copies_name());
        f = fopen(path, "rb");
        if (f) {
            fclose(f);
            return (k);
        }
    }
    return (0);
}

static int copies_twin(int n, char *path, size_t size)
{
    const char *dot = strrchr(BRIDGE_NATIVE_PATH, '.');
    char bytes[1 << 16];
    FILE *in = fopen(BRIDGE_NATIVE_PATH, "rb");
    FILE *out = nullptr;
    size_t got = 0;
    int failed = 0;

    snprintf(path, size, "%s_twin%d%s", getenv("TEST_COPIES"), n, dot);
    out = in ? fopen(path, "wb") : nullptr;
    failed = !out;
    while (out && (got = fread(bytes, 1, sizeof(bytes), in)) > 0)
        failed |= fwrite(bytes, 1, got, out) != got;
    failed |= out && fclose(out) != 0;
    if (in)
        fclose(in);
    return (failed);
}

static int copies_library(copies_side_t *s, int n)
{
    backend_err_t err = {};

    if (copies_twin(n, s->path, sizeof(s->path)))
        return (printf("FAIL: cannot copy the backend\n"), 1);
    s->lib = backend_open(s->path, &s->api, &err);
    if (!s->lib)
        return (printf("FAIL: %s\n", err.text), 1);
    return (0);
}

static int copies_backend(copies_side_t *s)
{
    backend_err_t err = {};
    backend_setting_t copies = { "copies", BACKEND_STRING, {},
        { .s = getenv("TEST_COPIES") } };

    s->be = s->api.backend_create(&copies, 1, &err);
    if (!s->be)
        return (printf("FAIL: %s\n", err.text), 1);
    return (0);
}

static void copies_close(copies_side_t *s)
{
    backend_close(s->lib);
    (void)remove(s->path);
}

static int copies_load(const copies_side_t *s)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NUNLOAD_PATH };
    backend_module_t *m = s->api.module_compile(s->be, &source, &err);
    int folder = m ? copies_folder(getenv("TEST_COPIES")) : -1;

    if (m)
        s->api.module_destroy(m);
    s->api.backend_destroy(s->be);
    return (folder);
}

/*
** Two backends use one folder of copies, one after the other. With
** copies-one-library, both come from one copy of the library, and its count
** gives the second image a new folder. With copies-two-libraries, each comes
** from its own copy of the library, each with its own count, as a count of
** each backend would be: the second image then has the folder of the first.
*/
int direct_copies(const char *mode)
{
    copies_side_t side[2] = {};
    bool two = !strcmp(mode, "copies-two-libraries");
    int first = 0;
    int second = 0;

    if (copies_library(&side[0], two ? 2 : 1)
        || (two && copies_library(&side[1], 3)))
        return (1);
    if (!two)
        side[1] = side[0];
    first = copies_backend(&side[0]) ? -1 : copies_load(&side[0]);
    second = copies_backend(&side[1]) ? -1 : copies_load(&side[1]);
    printf("%s: the second backend copies into %s folder\n", mode,
        first == second ? "the same" : "a new");
    copies_close(&side[0]);
    if (two)
        copies_close(&side[1]);
    return (first <= 0 || second <= 0);
}
