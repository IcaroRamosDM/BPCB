#define _POSIX_C_SOURCE 200809L
#include "bancada.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static json_object *run(const char *root, const char *test, json_object *values, int cancel) {
    bc_job *job = bc_job_start("run", root, "demonstracao-v1", test, "", values);
    assert(job);
    json_object *end = NULL;
    if (cancel)
        bc_job_cancel(job);
    do {
        json_object *ev;
        while ((ev = bc_job_next(job))) {
            if (!strcmp(bc_str(ev, "type"), "finished")) {
                if (end)
                    json_object_put(end);
                end = bc_clone(ev);
            }
            json_object_put(ev);
        }
        if (end)
            break;
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
    } while (1);
    bc_job_free(job);
    return end;
}

static void check_late_failure(int limit_bytes) {
    bc_error error = {{0}};
    json_object *record = bc_record_new("board", "test", NULL, &error);
    assert(record);
    if (limit_bytes) {
        json_object_object_add(record, "recorded_bytes", json_object_new_int(3 * 1024 * 1024));
    } else {
        json_object *status = json_tokener_parse("{\"type\":\"status\"}");
        for (int i = 0; i < 2048; ++i)
            bc_history_event(record, status);
        json_object_put(status);
    }
    size_t retained = json_object_array_length(bc_get(record, "events"));
    json_object *reading = json_tokener_parse("{\"type\":\"measurement\",\"verdict\":\"pass\"}");
    bc_history_event(record, reading);
    assert(json_object_get_boolean(bc_get(record, "events_truncated")));
    assert(!json_object_get_boolean(bc_get(record, "measurement_failed")));
    json_object_object_add(reading, "verdict", json_object_new_string("none"));
    bc_history_event(record, reading);
    assert(!json_object_get_boolean(bc_get(record, "measurement_inconclusive")));
    json_object_object_add(reading, "byte_comparison", json_object_new_boolean(1));
    json_object_object_add(reading, "expected_bytes", json_object_new_string("12 22"));
    json_object_object_add(reading, "received_bytes", json_object_new_string("GG"));
    bc_assess(reading);
    bc_history_event(record, reading);
    assert(json_object_get_boolean(bc_get(record, "measurement_inconclusive")));
    json_object_object_add(reading, "verdict", json_object_new_string("fail"));
    bc_history_event(record, reading);
    json_object_object_add(reading, "verdict", json_object_new_string("pass"));
    bc_history_event(record, reading);
    assert(json_object_get_boolean(bc_get(record, "measurement_failed")));
    assert(!strcmp(bc_record_verdict(record), "Comparação reprovada"));
    assert(!strcmp(bc_str(bc_get(record, "byte_summary"), "verdict"), "fail"));
    assert(json_object_array_length(bc_get(record, "events")) == retained);
    json_object_put(reading);
    json_object_put(record);
}

static void check_null_criteria(void) {
    const char *fields[] = {"expected", "expected_min", "expected_max", "byte_comparison"};
    for (size_t i = 0; i < sizeof fields / sizeof fields[0]; ++i) {
        bc_error error = {{0}};
        json_object *record = bc_record_new("board", "test", NULL, &error);
        json_object *reading = json_tokener_parse("{\"type\":\"measurement\",\"value\":0}");
        assert(record && reading);
        json_object_object_add(reading, fields[i], NULL);
        bc_assess(reading);
        bc_history_event(record, reading);
        assert(json_object_get_boolean(bc_get(record, "measurement_inconclusive")));
        json_object_put(reading);
        json_object_put(record);
    }
}

static void exported_partial_history(const char *root) {
    bc_error e = {{0}};
    char path[4096];
    json_object *record = bc_history_begin(root, "test", "byte-check", NULL, &e);
    assert(record);
    json_object_object_add(record, "recorded_bytes", json_object_new_int(3 * 1024 * 1024));
    json_object *m = json_tokener_parse(
        "{\"type\":\"measurement\",\"byte_comparison\":true,"
        "\"expected_bytes\":\"12 22\",\"received_bytes\":\"12 23\",\"communication_valid\":true}");
    json_object_object_add(m, "step_id", json_object_new_string("entrada_2"));
    bc_assess(m);
    bc_history_event(record, m);
    assert(!strcmp(bc_str(bc_get(record, "byte_summary"), "step_id"), "entrada_2"));
    json_object_put(m);
    json_object *end = json_tokener_parse("{\"type\":\"result\",\"status\":\"ok\"}");
    assert(!bc_history_finish(root, record, end, &e));
    json_object_put(end);
    const char *id = bc_str(record, "id");
    assert(!bc_path(path, sizeof path, root, "bytes.csv", &e));
    assert(!bc_history_export(root, id, path, &e));
    FILE *csv = fopen(path, "r");
    assert(csv);
    char output[2048];
    size_t length = fread(output, 1, sizeof output - 1, csv);
    output[length] = 0;
    assert(!fclose(csv));
    assert(strstr(output, "histórico parcial") && strstr(output, "fail") &&
           strstr(output, "Byte 2, bit 0") && strstr(output, "Etapa entrada_2"));
    assert(!bc_history_delete(root, id, &e));
    json_object_put(record);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    check_null_criteria();
    check_late_failure(0);
    check_late_failure(1);
    char root[] = "/tmp/bpcb-history-XXXXXX";
    assert(mkdtemp(root));
    bc_error e = {{0}};
    char package[4096], path[4096];
    assert(!bc_path(package, sizeof package, argv[1], "Demonstracao-V1.bancada", &e));
    assert(!bc_install(root, package, "", &e));
    json_object *v = json_object_new_object(), *end = run(root, "corrente", v, 0);
    assert(!strcmp(bc_str(end, "status"), "ok"));
    assert(!*bc_str(end, "history_id"));
    json_object_put(end);
    assert(!bc_path(path, sizeof path, root, "results", &e));
    assert(access(path, F_OK) < 0);
    json_object *settings = json_tokener_parse("{\"enabled\":\"false\"}");
    json_object_object_add(v, "history", settings);
    end = run(root, "corrente", v, 0);
    assert(!*bc_str(end, "history_id"));
    json_object_put(end);
    assert(access(path, F_OK) < 0);
    settings = json_tokener_parse("{\"enabled\":true,\"physical_board\":\"PCB-1\",\"device\":\"="
                                  "SUM(1,2)\",\"operator\":\"Ícaro\"}");
    json_object_object_add(v, "history", settings);
    end = run(root, "corrente", v, 0);
    assert(!strcmp(bc_str(end, "status"), "ok"));
    char id[64];
    snprintf(id, sizeof id, "%s", bc_str(end, "history_id"));
    assert(*id);
    json_object_put(end);
    json_object *record = bc_history_read(root, id, &e);
    assert(record);
    assert(!strcmp(bc_str(record, "status"), "ok"));
    assert(bc_get(record, "snapshot"));
    assert(json_object_array_length(bc_get(record, "events")) > 2);
    json_object_put(record);
    assert(!bc_path(path, sizeof path, root, "results.csv", &e));
    assert(!bc_history_export(root, id, path, &e));
    assert(bc_history_export(root, id, path, &e) < 0);
    e.text[0] = 0;
    FILE *f = fopen(path, "r");
    assert(f);
    char text[8192];
    size_t n = fread(text, 1, sizeof text - 1, f);
    text[n] = 0;
    fclose(f);
    assert(strstr(text, "'=SUM(1,2)"));
    assert(strstr(text, "Simulação"));
    end = run(root, "missing", v, 0);
    assert(!strcmp(bc_str(end, "status"), "error"));
    assert(*bc_str(end, "history_id"));
    json_object_put(end);
    end = run(root, "corrente", v, 1);
    assert(!strcmp(bc_str(end, "status"), "cancelled"));
    assert(*bc_str(end, "history_id"));
    json_object_put(end);
    record = bc_history_begin(root, "test", "unfinished", settings, &e);
    assert(record);
    char incomplete[64];
    snprintf(incomplete, sizeof incomplete, "%s", bc_str(record, "id"));
    json_object_put(record);
    record = bc_history_read(root, incomplete, &e);
    assert(!strcmp(bc_str(record, "status"), "incomplete"));
    json_object_put(record);
    assert(!bc_history_read(root, "../../ui.json", &e));
    e.text[0] = 0;
    assert(bc_history_delete(root, "../ui.json", &e) < 0);
    e.text[0] = 0;
    json_object *list = bc_history_list(root, &e);
    assert(list && json_object_array_length(bc_get(list, "items")) == 4);
    json_object_put(list);
    assert(!bc_history_delete(root, id, &e));
    assert(!bc_history_read(root, id, &e));
    e.text[0] = 0;
    json_object_object_add(settings, "enabled", json_object_new_boolean(0));
    end = run(root, "corrente", v, 0);
    assert(!*bc_str(end, "history_id"));
    json_object_put(end);
    list = bc_history_list(root, &e);
    assert(list && json_object_array_length(bc_get(list, "items")) == 3);
    json_object_put(list);
    exported_partial_history(root);
    json_object_put(v);
    puts("Histórico: opt-in, persistência, falha, cancelamento, execução incompleta, CSV, caminhos "
         "e exclusão OK.");
    return 0;
}
