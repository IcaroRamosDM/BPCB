#define _POSIX_C_SOURCE 200809L
#include "bancada.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#ifdef _WIN32
#undef isfinite
#define isfinite __builtin_isfinite
#endif

static double time_scale(const char *unit) {
    if (!strcmp(unit, "s"))
        return 1;
    if (!strcmp(unit, "ms"))
        return 0.001;
    if (!strcmp(unit, "us") || !strcmp(unit, "µs") || !strcmp(unit, "μs"))
        return 0.000001;
    return 0;
}

int bc_convert_reading(double value, const char *from, const char *to, double *out, bc_error *e) {
    if (!from || !to || !out || !isfinite(value))
        return bc_fail(e, "Leitura ou unidade inválida.");
    double factor = 1;
    if (strcmp(from, to)) {
        if (!strcmp(from, "V") && !strcmp(to, "mV"))
            factor = 1000;
        else if (!strcmp(from, "mV") && !strcmp(to, "V"))
            factor = 0.001;
        else {
            double source = time_scale(from), destination = time_scale(to);
            if (!source || !destination)
                return bc_fail(e, "Não é possível converter de %s para %s.", from, to);
            factor = source / destination;
        }
    }
    double converted = value * factor;
    if (!isfinite(converted) || (value != 0 && converted == 0))
        return bc_fail(e, "Leitura fora da faixa numérica.");
    *out = converted;
    return 0;
}

int bc_parse_reading(const char *text, const char *base, const char *display, double *out,
                     bc_error *e) {
    if (!text || strlen(text) > 100)
        return bc_fail(e, "Leitura muito longa.");
    char input[104];
    strcpy(input, text);
    for (char *p = input; *p; p++)
        if (*p == ',')
            *p = '.';
    errno = 0;
    char *end;
    double value = g_ascii_strtod(input, &end);
    if (end == input || errno || !isfinite(value))
        return bc_fail(e, "Digite uma leitura finita, por exemplo 10 mV ou 0,010 V.");
    while (isspace((unsigned char)*end))
        end++;
    char *tail = end + strlen(end);
    while (tail > end && isspace((unsigned char)tail[-1]))
        *--tail = 0;
    const char *unit = *end ? end : display;
    return bc_convert_reading(value, unit, base, out, e);
}

void bc_local_time(const char *iso, char *out, size_t capacity) {
    GDateTime *utc = g_date_time_new_from_iso8601(iso, NULL),
              *local = utc ? g_date_time_to_local(utc) : NULL;
    char *text = local ? g_date_time_format(local, "%d/%m/%Y %H:%M:%S %z") : NULL;
    snprintf(out, capacity, "%s", text ? text : iso);
    g_free(text);
    if (local)
        g_date_time_unref(local);
    if (utc)
        g_date_time_unref(utc);
}
