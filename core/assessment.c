#include "bancada.h"
#include "communication.h"
#include <string.h>
#include <math.h>
#ifdef _WIN32
#undef isfinite
#define isfinite __builtin_isfinite
#endif
#include <stdio.h>
#include <float.h>

/* O texto JSON pode conter NUL. O conversor hexadecimal lê uma string C e
 * aceitaria apenas o prefixo, ignorando o restante do campo. */
static int read_byte_field(json_object *measurement, const char *key, uint8_t bytes[BC_COMM_MAX],
                           size_t *length) {
    json_object *field = bc_get(measurement, key);
    if (!json_object_is_type(field, json_type_string))
        return 0;
    const char *text = json_object_get_string(field);
    if (!text || strlen(text) != (size_t)json_object_get_string_len(field))
        return 0;
    bc_error error = {{0}};
    return bc_comm_hex(text, bytes, BC_COMM_MAX, length, &error) == 0 && *length > 0;
}

/* A máscara efetiva inclui o comprimento real da última palavra JTAG.
 * Uma máscara válida sem nenhum bit ativo não representa aprovação. */
int bc_review_bytes(json_object *measurement, bc_byte_review *out) {
    if (!measurement || !out)
        return 0;
    *out = (bc_byte_review){0};
    size_t n = 0, r = 0, m = 0;
    if (!read_byte_field(measurement, "expected_bytes", out->expected, &n) ||
        !read_byte_field(measurement, "received_bytes", out->received, &r) || r != n)
        return 0;
    // The byte pair can be shown even when the mask is unusable.
    out->count = n;
    memset(out->mask, 255, n);
    if (json_object_object_get_ex(measurement, "mask_bytes", NULL) &&
        (!read_byte_field(measurement, "mask_bytes", out->mask, &m) || m != n))
        return 0;
    json_object *bits = NULL;
    if (json_object_object_get_ex(measurement, "comparison_bits", &bits)) {
        int64_t count = json_object_get_int64(bits);
        if (!json_object_is_type(bits, json_type_int) || count <= (int64_t)(n - 1) * 8 ||
            count > (int64_t)n * 8)
            return 0;
        if (count % 8)
            out->mask[n - 1] &= (uint8_t)((1u << (unsigned)(count % 8)) - 1);
    }
    for (size_t i = 0; i < n; i++) {
        unsigned change = out->expected[i] ^ out->received[i];
        for (unsigned bit = 0; bit < 8; bit++) {
            unsigned flag = 1u << bit;
            if (!(out->mask[i] & flag)) {
                if (change & flag)
                    out->ignored++;
                continue;
            }
            out->considered++;
            if (change & flag) {
                if (!out->differences) {
                    out->first_byte = i;
                    out->first_bit = bit;
                }
                out->differences++;
            }
        }
    }
    return 1;
}

const char *bc_measurement_label(json_object *m) {
    const char *v = bc_str(m, "verdict");
    json_object *flag = NULL;
    const int comparison =
        json_object_object_get_ex(m, "byte_comparison", &flag) &&
        (!json_object_is_type(flag, json_type_boolean) || json_object_get_boolean(flag));
    if (!strcmp(v, "pass"))
        return comparison ? bc_tr("Comparação aprovada") : bc_tr("Dentro da faixa");
    if (!strcmp(v, "fail"))
        return comparison ? bc_tr("Comparação reprovada") : bc_tr("Fora da faixa");
    return comparison || json_object_object_get_ex(m, "expected", NULL) ||
                   json_object_object_get_ex(m, "expected_min", NULL) ||
                   json_object_object_get_ex(m, "expected_max", NULL)
               ? bc_tr("Inconclusivo")
               : bc_tr("Sem comparação");
}

/* Comparacoes numericas ficam no nucleo, com criterio visivel e reproduzivel. */
void bc_assess(json_object *measurement) {
    const char *verdict = "none";
    char criterion[192];
    snprintf(criterion, sizeof criterion, "%s", bc_tr("Sem referência definida"));
    /* O json-c representa null com um ponteiro nulo. A presença da chave ainda
       importa: um critério recebido sem valor não deve aprovar pelo protocolo. */
    json_object *reference = NULL;
    int has_reference = json_object_object_get_ex(measurement, "expected", &reference);
    double expected = json_object_get_double(reference), value = bc_num(measurement, "value");
    double percent = bc_num(measurement, "tolerance_pct"),
           absolute = bc_num(measurement, "tolerance_abs");
    if (reference &&
        (json_object_is_type(reference, json_type_int) ||
         json_object_is_type(reference, json_type_double)) &&
        isfinite(expected) && isfinite(percent) && isfinite(absolute) && percent >= 0 &&
        percent <= 100 && absolute >= 0) {
        /* Evite arredondar o produto antes da divisão, inclusive em 50% e 100%.
         * Sete bits extras de expoente comportam o fator máximo de 100. */
        const double magnitude = fabs(expected);
#if LDBL_MAX_EXP >= DBL_MAX_EXP + 7
        const double relative = (double)((long double)magnitude * percent / 100.0L);
#else
        const double relative = magnitude * (percent / 100.0);
#endif
        const double tolerance = fmax(relative, absolute);
        /* Desconte primeiro a maior parcela para preservar o menor desvio.
         * Sinais iguais exigem maior <= menor + margem. Com sinais opostos,
         * a soma das magnitudes é que precisa caber na margem. */
        const double measured = fabs(value);
        const double larger = fmax(magnitude, measured);
        const double smaller = fmin(magnitude, measured);
        const int same_sign = (value < 0.0) == (expected < 0.0);
        const int inside =
            isfinite(value) &&
            (same_sign ? larger - fmax(smaller, tolerance) <= fmin(smaller, tolerance)
                       : larger <= tolerance && smaller <= tolerance - larger);
        verdict = inside ? "pass" : "fail";
        snprintf(criterion, sizeof criterion, "%.6g ± %.3g %s", expected, tolerance,
                 bc_str(measurement, "unit"));
    }
    json_object *low = NULL, *high = NULL;
    int has_low = json_object_object_get_ex(measurement, "expected_min", &low);
    int has_high = json_object_object_get_ex(measurement, "expected_max", &high);
    if (low && high &&
        (json_object_is_type(low, json_type_double) || json_object_is_type(low, json_type_int)) &&
        (json_object_is_type(high, json_type_double) || json_object_is_type(high, json_type_int)) &&
        isfinite(json_object_get_double(low)) && isfinite(json_object_get_double(high)) &&
        json_object_get_double(low) <= json_object_get_double(high)) {
        double minimum = json_object_get_double(low), maximum = json_object_get_double(high);
        verdict = value >= minimum && value <= maximum ? "pass" : "fail";
        snprintf(criterion, sizeof criterion, "%.6g a %.6g %s", minimum, maximum,
                 bc_str(measurement, "unit"));
    }
    json_object *comparison = NULL, *protocol = NULL;
    int has_comparison = json_object_object_get_ex(measurement, "byte_comparison", &comparison);
    int has_protocol = json_object_object_get_ex(measurement, "communication_valid", &protocol);
    if (has_comparison && !json_object_is_type(comparison, json_type_boolean)) {
        verdict = "none";
        snprintf(criterion, sizeof criterion, bc_tr("Indicador de comparação de bytes inválido"));
    } else if (json_object_get_boolean(comparison)) {
        bc_byte_review review;
        if (json_object_object_get_ex(measurement, "mask_bytes", NULL) &&
            !bc_get(measurement, "mask_bytes")) {
            verdict = "none";
            snprintf(criterion, sizeof criterion,
                     bc_tr("Máscara nula. Informe os bits a comparar ou omita a máscara para "
                           "comparar todos."));
        } else if (!bc_review_bytes(measurement, &review)) {
            verdict = "none";
            snprintf(criterion, sizeof criterion,
                     bc_tr("Comparação de bytes inválida ou incompleta. Confira dados e máscara."));
        } else if (!review.considered) {
            verdict = "none";
            snprintf(criterion, sizeof criterion,
                     bc_tr("A máscara não selecionou nenhum bit. Revise o critério."));
        } else if (review.differences) {
            verdict = "fail";
            snprintf(criterion, sizeof criterion,
                     bc_tr("Byte %zu, bit %u difere (%02X / %02X). Bits divergentes: %zu de %zu."),
                     review.first_byte + 1, review.first_bit,
                     (unsigned)review.expected[review.first_byte],
                     (unsigned)review.received[review.first_byte], review.differences,
                     review.considered);
        } else {
            verdict = "pass";
            snprintf(
                criterion, sizeof criterion,
                bc_tr("Comparação de %zu bytes. %zu bits conferem. Diferenças ignoradas: %zu."),
                review.count, review.considered, review.ignored);
        }
    }
    /* Receber um quadro válido não comprova que seus dados atendem ao ensaio. */
    else if (json_object_is_type(protocol, json_type_boolean) &&
             json_object_get_boolean(protocol) && !has_reference &&
             ((!has_low && !has_high) || (low && high && json_object_get_double(low) == -DBL_MAX &&
                                          json_object_get_double(high) == DBL_MAX))) {
        verdict = isfinite(value) ? "pass" : "fail";
        snprintf(criterion, sizeof criterion, "%s",
                 isfinite(value) ? bc_tr("Resposta válida do protocolo/componente; limites "
                                         "elétricos no critério do ensaio")
                                 : bc_tr("Valor de comunicação não finito"));
    }
    if (has_protocol &&
        (!json_object_is_type(protocol, json_type_boolean) || !json_object_get_boolean(protocol))) {
        verdict = "fail";
        snprintf(criterion, sizeof criterion,
                 bc_tr("Protocolo/componente retornou resposta inválida ou incompleta"));
    }
    json_object_object_add(measurement, "verdict", json_object_new_string(verdict));
    json_object_object_add(measurement, "criterion", json_object_new_string(criterion));
}

/* A reprodução e a transação direta usam a mesma decisão da medição.
 * Um resultado inconclusivo interrompe a sequência sem autorizar nova leitura. */
void bc_check_response(json_object *result, json_object *operation, int jtag) {
    json_object *check = json_object_new_object();
    json_object_object_add(check, "byte_comparison", json_object_new_boolean(1));
    json_object_object_add(check, "expected_bytes", json_object_get(bc_get(operation, "expect")));
    json_object_object_add(check, "received_bytes", json_object_get(bc_get(result, "received")));
    json_object_object_add(check, "communication_valid", json_object_new_boolean(1));
    if (json_object_object_get_ex(operation, "mask", NULL))
        json_object_object_add(check, "mask_bytes", json_object_get(bc_get(operation, "mask")));
    if (jtag)
        json_object_object_add(check, "comparison_bits",
                               json_object_get(bc_get(operation, "bits")));
    bc_assess(check);
    json_object_object_add(result, "matched",
                           json_object_new_boolean(!strcmp(bc_str(check, "verdict"), "pass")));
    json_object_object_add(result, "byte_check", check);
}

/* Guarde a posição na sequência junto ao resultado. Dois comandos podem ter o
 * mesmo rótulo, e o trecho detalhado pode ficar fora do limite do histórico. */
json_object *bc_byte_measurement(json_object *result, const char *label, size_t step) {
    json_object *check = bc_get(result, "byte_check"), *matched = bc_get(result, "matched");
    if (!step || !json_object_is_type(check, json_type_object) ||
        !json_object_is_type(matched, json_type_boolean))
        return NULL;
    json_object *event = bc_clone(check);
    if (!event)
        return NULL;
    char position[3 * sizeof step + 1];
    snprintf(position, sizeof position, "%zu", step);
    const char *title = label && *label ? label : bc_tr("Resposta esperada");

    struct {
        const char *key;
        json_object *value;
    } fields[] = {
        {"type", json_object_new_string("measurement")},
        {"step_id", json_object_new_string(position)},
        {"label", json_object_new_string(title)},
        {"value", json_object_new_int(json_object_get_boolean(matched))},
        {"unit", json_object_new_string("booleano")},
        {"source", json_object_new_string(bc_tr("Comparação dos bytes recebidos"))},
    };

    const size_t count = sizeof fields / sizeof *fields;
    for (size_t i = 0; i < count; i++) {
        if (!fields[i].value || json_object_object_add(event, fields[i].key, fields[i].value) < 0) {
            /* O evento já possui as referências anteriores a i. */
            for (size_t j = i; j < count; j++)
                json_object_put(fields[j].value);
            json_object_put(event);
            return NULL;
        }
    }
    return event;
}
