#include "language.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *pt, *en, *es;
} message;

static const message catalog[] = {
#include "translations.def"
};

static bc_language active = BC_PT_BR;

int bc_language_parse(const char *code, bc_language *out) {
    if (!out || !code)
        return 0;
    if (!strcmp(code, "pt-BR"))
        *out = BC_PT_BR;
    else if (!strcmp(code, "en"))
        *out = BC_EN;
    else if (!strcmp(code, "es"))
        *out = BC_ES;
    else
        return 0;
    return 1;
}

const char *bc_language_code(bc_language value) {
    switch (value) {
        case BC_EN:
            return "en";
        case BC_ES:
            return "es";
        default:
            return "pt-BR";
    }
}

bc_language bc_language_current(void) {
    return active;
}

void bc_language_start(bc_language value) {
    active = value;
}

void bc_language_environment(void) {
    bc_language selected = BC_PT_BR;
    bc_language_parse(getenv("BPCB_LANG"), &selected);
    bc_language_start(selected);
}

static int match_source(const void *key, const void *row) {
    const message *entry = row;
    return strcmp(key, entry->pt);
}

const char *bc_tr(const char *source) {
    if (!source || active == BC_PT_BR)
        return source;
    const message *entry = bsearch(source, catalog, sizeof catalog / sizeof catalog[0],
                                   sizeof catalog[0], match_source);
    if (!entry)
        return source;
    return active == BC_EN ? entry->en : entry->es;
}

const char *bc_example_text(const char *package_id, const char *source) {
    static const struct {
        const char *id;
        const char *text;
    } examples[] = {

#include "example_text.def"
    };
    if (!source || !package_id || active == BC_PT_BR)
        return source;
    for (size_t i = 0; i < sizeof examples / sizeof examples[0]; ++i) {
        if (!strcmp(package_id, examples[i].id) && !strcmp(source, examples[i].text))
            return bc_tr(source);
    }
    return source;
}
