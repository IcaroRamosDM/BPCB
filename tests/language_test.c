#include "bancada.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *pt, *en, *es;
} translation;

static const translation catalog[] = {
#include "../core/translations.def"
};

static const char *next_specifier(const char *cursor) {
    return strchr(cursor, '%');
}

static size_t specifier_length(const char *specifier) {
    size_t length = strspn(specifier + 1, "-+#0 .123456789*hljztL") + 1;
    /* Textos descritivos também podem terminar com uma porcentagem literal. */
    if (!specifier[length] || !strchr("diouxXfFeEgGaAcsp%", specifier[length]))
        return 1;
    return length + 1;
}

static void check_formats(const char *source, const char *translated) {
    /* Nunca permitir que uma tradução introduza outro argumento ou troque seu tipo. */
    const char *left = next_specifier(source), *right = next_specifier(translated);
    while (left && right) {
        const size_t length = specifier_length(left);
        assert(length == specifier_length(right));
        assert(!strncmp(left, right, length));
        left = next_specifier(left + length);
        right = next_specifier(right + length);
    }
    assert(!left && !right);
}

static size_t occurrences(const char *text, const char *token) {
    size_t count = 0;
    const size_t length = strlen(token);
    while ((text = strstr(text, token))) {
        ++count;
        text += length;
    }
    return count;
}

static void check_technical_terms(const translation *row) {
    /* Identificadores de barramento, medidas e extensões não são texto livre. */
    static const char *const terms[] = {
        "I²C", "SPI", "USB", "UART", "NACK", "eFuses", "GND",    "VAVG",     "VPP",
        "DAC", "ADC", "CH1", "CH2",  "AVDD", "CH341T", "CH347T", ".bancada",
    };
    for (size_t i = 0; i < sizeof terms / sizeof terms[0]; ++i) {
        const size_t count = occurrences(row->pt, terms[i]);
        assert(occurrences(row->en, terms[i]) == count);
        assert(occurrences(row->es, terms[i]) == count);
    }
}

static void check_catalog(void) {
    const size_t count = sizeof catalog / sizeof catalog[0];
    for (size_t i = 0; i < count; ++i) {
        const translation *row = &catalog[i];
        assert(*row->pt && *row->en && *row->es);
        if (i)
            assert(strcmp(catalog[i - 1].pt, row->pt) < 0);
        check_technical_terms(row);
        check_formats(row->pt, row->en);
        check_formats(row->pt, row->es);
        bc_language_start(BC_PT_BR);
        assert(!strcmp(bc_tr(row->pt), row->pt));
        bc_language_start(BC_EN);
        assert(!strcmp(bc_tr(row->pt), row->en));
        bc_language_start(BC_ES);
        assert(!strcmp(bc_tr(row->pt), row->es));
    }
    printf("%zu mensagens em três idiomas\n", count);
}

static void check_operator_data(void) {
    bc_language selected = BC_ES;
    assert(!bc_language_parse("pt", &selected) && selected == BC_ES);
    assert(!bc_language_parse("fr", &selected) && selected == BC_ES);
    assert(!bc_language_parse(NULL, &selected) && selected == BC_ES);
    assert(bc_language_parse("pt-BR", &selected) && selected == BC_PT_BR);
    assert(bc_language_parse("es", &selected) && selected == BC_ES);
    assert(bc_language_parse("en", &selected) && selected == BC_EN);
    bc_language_start(selected);
    assert(!strcmp(bc_tr("Instalar bancada"), "Install bench"));
    assert(!strcmp(bc_example_text("demonstracao-v1", "Tensão simulada"), "Simulated voltage"));
    assert(!strcmp(bc_example_text("outro-projeto", "Tensão simulada"), "Tensão simulada"));
    assert(!strcmp(bc_example_text("demonstracao-v1", "Meu valor"), "Meu valor"));
    const char *data = "Tensão simulada / Linha 2 / %s";
    bc_error error = {{0}};
    assert(bc_fail(&error, "Criar pasta: %s", data) < 0);
    assert(strstr(error.text, data));
    assert(strstr(error.text, "Criar pasta") == NULL);
}

int main(void) {
    check_catalog();
    check_operator_data();
    return 0;
}
