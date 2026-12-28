    Dialog *history_dialog = nullptr, *record_dialog = nullptr;
    Button *history_open, *history_close, *history_export, *history_delete, *record_setup;
    Button *history_pdf, *history_mark, *history_compare;
    Fl_Check_Button *record_enabled;
    Fl_Input *record_board, *record_device, *record_operator, *history_filter;
    Fl_Hold_Browser *history_entries;
    Fl_Text_Buffer history_text;
    Fl_Text_Display *history_detail;

    struct HistoryRow {
        std::string id, label, search_text;
    };

    Fl_Box *history_note;
    Button *history_clear;
    std::vector<HistoryRow> history_rows;
    std::vector<std::string> history_ids;
    std::string history_selected, history_list_warning;

    const char *run_status(const char *s) {
        return !std::strcmp(s, "ok")          ? bc_tr("Concluído")
               : !std::strcmp(s, "error")     ? bc_tr("Falhou")
               : !std::strcmp(s, "cancelled") ? bc_tr("Interrompido")
                                              : bc_tr("Sem conclusão registrada");
    }

    void make_history() {
        record_dialog = new Dialog(650, 430, bc_tr("BPCB · Identificação do ensaio"));
        record_dialog->minw = 650;
        record_dialog->minh = 430;
        record_dialog->size_range(650, 430);
        record_dialog->set_modal();
        auto *title = label(bc_tr("Identificação do ensaio"), 23, true);
        rect(title, 24, 20, 602, 36);
        auto *note = label(
            bc_tr("Identificação opcional para o resultado e o relatório PDF. Gravar no histórico "
                  "depende de “Guardar resultado”. Não altera a calibração selecionada."),
            14);
        rect(note, 24, 66, 602, 60);
        const char *names[] = {bc_tr("Placa física"), bc_tr("Dispositivo / injetor"),
                               bc_tr("Operador")};
        Fl_Input **inputs[] = {&record_board, &record_device, &record_operator};
        for (int i = 0; i < 3; i++) {
            auto *l = label(names[i], 13);
            rect(l, 24, 141 + i * 67, 195, 22);
            *inputs[i] = new StableInput(220, 135 + i * 67, 404, 38);
            (*inputs[i])->box(input_box);
            (*inputs[i])->maximum_size(256);
        }
        auto *done = new Button(bc_tr("Concluir"), 1);
        rect(done, 470, 370, 154, 38);
        done->callback(
            [](Fl_Widget *, void *v) {
                static_cast<App *>(v)->record_dialog->hide();
            },
            this);
        record_dialog->on_close = [this] {
            record_dialog->hide();
        };
        record_dialog->on_layout = [] {};
        record_dialog->end();
        history_dialog = new Dialog(1040, 720, bc_tr("BPCB · Histórico de resultados"));
        history_dialog->minw = 800;
        history_dialog->minh = 560;
        history_dialog->size_range(800, 560);
        auto *search_label = label(
            bc_tr("Buscar por data, placa, teste, dispositivo, operador ou estado"), 14, true);
        auto *entries_title = label(bc_tr("Registros"), 15, true);
        auto *detail_title = label(bc_tr("Detalhes do ensaio"), 15, true);
        history_note = label("", 13);
        history_filter = new StableInput(0, 0, 100, 34);
        history_filter->box(input_box);
        history_filter->maximum_size(256);
        history_filter->tooltip(
            bc_tr("Busque por data local ou ISO, placa, teste, dispositivo, operador ou estado."));
        history_filter->when(FL_WHEN_CHANGED);
        history_filter->callback(
            [](Fl_Widget *, void *v) {
                static_cast<App *>(v)->filter_history();
            },
            this);
        history_clear = new Button(bc_tr("Limpar busca"));
        history_clear->callback(
            [](Fl_Widget *, void *context) {
                auto *app = static_cast<App *>(context);
                app->history_filter->value("");
                app->filter_history();
                app->history_filter->take_focus();
            },
            this);
        history_entries = new Fl_Hold_Browser(0, 0, 100, 100);
        history_entries->format_char(0);
        history_entries->textsize(13);
        history_entries->callback(
            [](Fl_Widget *, void *v) {
                auto *a = static_cast<App *>(v);
                int i = a->history_entries->value() - 1;
                if (!a->busy && i >= 0 && i < static_cast<int>(a->history_ids.size())) {
                    const auto &id = a->history_ids[static_cast<size_t>(i)];
                    if (id == a->history_selected && a->history_record)
                        return;
                    a->clear_history_record(bc_tr("Carregando detalhes do ensaio…"));
                    a->history_selected = id;
                    a->launch("history_read", a->history_selected);
                    if (!a->job) {
                        a->history_finished(
                            "history_read", nullptr, false,
                            bc_tr("Não foi possível iniciar a leitura do registro."));
                        a->history_controls();
                    }
                }
            },
            this);
        history_detail = display(history_text);
        history_export = new Button(bc_tr("Exportar CSV"));
        history_delete = new Button(bc_tr("Excluir registro"), 2);
        history_close = new Button(bc_tr("Fechar"));
        history_export->callback(
            [](Fl_Widget *, void *v) {
                static_cast<App *>(v)->export_history();
            },
            this);
        review_history = new Button(bc_tr("Ver critérios…"));
        review_history->callback(
            [](Fl_Widget *, void *ctx) {
                auto *a = static_cast<App *>(ctx);
                a->show_review(a->history_record);
            },
            this);
        history_pdf = new Button(bc_tr("Exportar PDF"));
        history_mark = new Button(bc_tr("Definir como A"));
        history_compare = new Button(bc_tr("Comparar com A"));
        history_pdf->callback(
            [](Fl_Widget *, void *v) {
                static_cast<App *>(v)->export_report(true);
            },
            this);
        history_mark->callback(
            [](Fl_Widget *, void *v) {
                auto *a = static_cast<App *>(v);
                if (!a->history_record)
                    return;
                if (a->comparison_reference)
                    json_object_put(a->comparison_reference);
                a->comparison_reference = bc_clone(a->history_record);
                a->history_note->copy_label(
                    bc_tr("Referência A definida. Selecione o segundo ensaio e "
                          "clique em Comparar com A."));
                a->history_controls();
            },
            this);
        history_compare->callback(
            [](Fl_Widget *, void *v) {
                static_cast<App *>(v)->show_comparison();
            },
            this);
        history_delete->callback(
            [](Fl_Widget *, void *v) {
                auto *a = static_cast<App *>(v);
                if (!a->busy && !a->history_selected.empty() &&
                    fl_choice(bc_tr("Excluir permanentemente este registro?"), bc_tr("Cancelar"),
                              bc_tr("Excluir"), nullptr) == 1)
                    a->launch("history_delete", a->history_selected);
            },
            this);
        history_close->callback(
            [](Fl_Widget *, void *v) {
                static_cast<App *>(v)->history_dialog->hide();
            },
            this);
        history_dialog->on_close = [this] {
            history_dialog->hide();
        };
        history_dialog->on_layout = [this, search_label, entries_title, detail_title] {
            int w = history_dialog->w(), h = history_dialog->h();
            int list_width = std::clamp(w * 2 / 5, 300, 490);
            int detail_x = 36 + list_width;
            rect(search_label, 20, 8, w - 40, 24);
            rect(history_filter, 20, 35, w - 184, 36);
            rect(history_clear, w - 150, 35, 130, 36);
            rect(history_note, 20, 76, w - 40, 32);
            rect(entries_title, 20, 116, list_width, 24);
            rect(detail_title, detail_x, 116, w - detail_x - 20, 24);
            rect(history_entries, 20, 146, list_width, h - 262);
            rect(history_detail, detail_x, 146, w - detail_x - 20, h - 262);
            rect(history_export, 20, h - 98, 146, 36);
            rect(history_pdf, 178, h - 98, 140, 36);
            rect(history_mark, 330, h - 98, 156, 36);
            rect(history_compare, 498, h - 98, 174, 36);
            rect(review_history, 190, h - 54, 164, 36);
            rect(history_delete, 20, h - 54, 158, 36);
            rect(history_close, w - 130, h - 54, 110, 36);
        };
        history_dialog->end();
    }

    void clear_history_record(const char *detail) {
        history_selected.clear();
        json_object_put(history_record);
        history_record = nullptr;
        history_text.text(detail);
    }

    static std::string history_search_key(const std::string &text) {
        char *valid = g_utf8_make_valid(text.c_str(), -1);
        char *folded = g_utf8_casefold(valid, -1);
        char *decomposed = g_utf8_normalize(folded, -1, G_NORMALIZE_NFD);
        std::string key;
        key.reserve(text.size());
        for (const char *p = decomposed; *p;) {
            const char *next = g_utf8_next_char(p);
            if (!g_unichar_ismark(g_utf8_get_char(p)))
                key.append(p, static_cast<size_t>(next - p));
            p = next;
        }
        g_free(decomposed);
        g_free(folded);
        g_free(valid);
        return key;
    }

    void set_history_list(json_object *data) {
        auto *items = bc_get(data, "items");
        history_rows.clear();
        size_t count =
            json_object_is_type(items, json_type_array) ? json_object_array_length(items) : 0;
        history_rows.reserve(count);
        for (size_t i = 0; i < count; i++) {
            auto *o = json_object_array_get_idx(items, i);
            auto *who = bc_get(o, "identity");
            char date[128];
            bc_local_time(bc_str(o, "started_at"), date, sizeof date);
            std::string brief = std::string(date).substr(0, 16) + "  ";
            if (*bc_record_verdict(o))
                brief += std::string(bc_record_verdict(o)) + " · ";
            brief += std::string(bc_str(o, "test_id")) + " · " + run_status(bc_str(o, "status"));
            std::string searchable = brief + " " + date + " " + bc_str(o, "started_at") + " " +
                                     bc_str(o, "board_id") + " " + bc_str(who, "physical_board") +
                                     " " + bc_str(who, "device") + " " + bc_str(who, "operator");
            history_rows.push_back(
                {bc_str(o, "id"), std::move(brief), history_search_key(searchable)});
        }
        history_list_warning.clear();
        if (bc_num(data, "skipped") > 0)
            history_list_warning += bc_tr(" Há registros que não puderam ser lidos.");
        if (json_object_get_boolean(bc_get(data, "truncated")))
            history_list_warning += bc_tr(" Lista limitada a 20.000 registros.");
        clear_history_record("");
        filter_history();
    }

    void filter_history() {
        const std::string needle = history_search_key(history_filter->value());
        history_entries->clear();
        history_ids.clear();
        int selected_row = 0;
        for (const auto &row : history_rows) {
            if (row.search_text.find(needle) == std::string::npos)
                continue;
            history_ids.push_back(row.id);
            history_entries->add(row.label.c_str());
            if (row.id == history_selected)
                selected_row = history_entries->size();
        }
        if (selected_row) {
            history_entries->value(selected_row);
        } else if (history_rows.empty()) {
            clear_history_record(
                bc_tr("Para salvar um ensaio, marque “Guardar resultado” antes de iniciá-lo."));
        } else if (history_ids.empty()) {
            clear_history_record(bc_tr("Altere ou limpe a busca para ver os registros."));
        } else {
            clear_history_record(
                bc_tr("Selecione um registro para ver medições, parâmetros e conferências."));
        }
        update_history_count();
        history_controls();
    }

    void update_history_count() {
        std::string note;
        if (history_rows.empty())
            note = history_list_warning.empty() ? bc_tr("Nenhum resultado guardado.")
                                                : bc_tr("Nenhum registro disponível.");
        else if (history_ids.empty())
            note = bc_tr("Nenhum registro corresponde à busca.");
        else if (history_ids.size() == history_rows.size())
            note = std::to_string(history_rows.size()) +
                   (history_rows.size() == 1 ? bc_tr(" registro") : bc_tr(" registros")) +
                   bc_tr(" · Horário local");
        else
            note = std::to_string(history_ids.size()) + bc_tr(" de ") +
                   std::to_string(history_rows.size()) +
                   (history_rows.size() == 1 ? bc_tr(" registro") : bc_tr(" registros")) +
                   bc_tr(" · Horário local");
        set_label(history_note, (note + history_list_warning).c_str());
    }

    void show_history() {
        if (busy)
            return;
        history_dialog->on_layout();
        clear_history_record("");
        set_label(history_note, bc_tr("Carregando histórico…"));
        skin(history_dialog);
        history_dialog->show();
        history_filter->take_focus();
        launch("history_list", "");
    }

    void history_controls() {
        if (!history_dialog)
            return;
        set_enabled(history_export, !busy && history_record);
        set_enabled(history_delete, !busy && history_record);
        set_enabled(history_entries, !busy);
        set_enabled(history_filter, !busy);
        set_enabled(history_clear, !busy && *history_filter->value());
        set_enabled(history_open, !busy);
        set_enabled(record_enabled, !busy);
        set_enabled(record_setup, !busy);
        set_enabled(review_history, !busy && has_byte_result(history_record));
        set_enabled(history_pdf, !busy && history_record);
        set_enabled(history_mark, !busy && history_record);
        set_enabled(history_compare, !busy && history_record && comparison_reference);
    }

    void export_history() {
        if (busy || history_selected.empty())
            return;
        Fl_Native_File_Chooser chooser;
        chooser.title(bc_tr("Exportar resultados para CSV"));
        chooser.type(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
        chooser.filter("CSV\t*.csv");
        chooser.preset_file((history_selected + ".csv").c_str());
        if (chooser.show() != 0 || !chooser.filename())
            return;
        std::string saved_board = board_id;
        board_id = history_selected;
        launch("history_export", chooser.filename());
        board_id = saved_board;
    }

    void history_finished(const std::string &op, json_object *end, bool ok,
                          const std::string &message) {
        if (!ok) {
            if (op == "history_read") {
                clear_history_record(bc_tr("Selecione um registro disponível."));
                history_entries->deselect();
            } else if (op == "history_list") {
                set_history_list(nullptr);
                history_text.text(bc_tr("Feche e abra o histórico para tentar novamente."));
            }
            history_note->copy_label(message.c_str());
            return;
        }
        if (op == "history_list") {
            set_history_list(bc_get(end, "data"));
        } else if (op == "history_read") {
            update_history_count();
            auto *record = bc_get(end, "data");
            auto *who = bc_get(record, "identity");
            std::ostringstream s;
            if (history_record)
                json_object_put(history_record);
            history_record = bc_clone(record);
            char local[128];
            bc_local_time(bc_str(record, "started_at"), local, sizeof local);
            if (*bc_record_verdict(record)) {
                s << bc_record_verdict(record) << "\n";
                if (auto *summary = bc_get(record, "byte_summary")) {
                    if (*bc_str(summary, "step_id"))
                        s << bc_tr("Etapa ") << bc_str(summary, "step_id") << " · ";
                    s << bc_str(summary, "criterion") << "\n";
                }
            }
            if (json_object_get_boolean(bc_get(record, "events_truncated")))
                s << bc_tr("Histórico parcial. Alguns detalhes foram omitidos.\n");
            s << local << " · " << run_status(bc_str(record, "status")) << "\n"
              << bc_str(record, "board_id") << " / " << bc_str(record, "test_id")
              << bc_tr("\nPlaca física: ") << bc_str(who, "physical_board")
              << bc_tr("\nDispositivo: ") << bc_str(who, "device") << bc_tr("\nOperador: ")
              << bc_str(who, "operator") << "\n\n"
              << bc_str(record, "message") << "\n\n";
            auto *events = bc_get(record, "events");
            for (size_t i = 0; i < json_object_array_length(events); i++) {
                auto *ev = json_object_array_get_idx(events, i);
                if (!std::strcmp(bc_str(ev, "type"), "measurement")) {
                    s << bc_measurement_label(ev) << " · " << bc_str(ev, "label") << ": "
                      << bc_num(ev, "value") << " " << bc_str(ev, "unit") << "\n";
                    if (*bc_str(ev, "source"))
                        s << bc_tr("Origem: ") << bc_str(ev, "source") << "\n";
                }
            }
            auto *snapshot = bc_get(record, "snapshot");
            s << bc_tr("\nPacote: ") << bc_str(snapshot, "version") << " · BPCB "
              << bc_str(record, "bpcb_version") << "\n";
            if (!std::strcmp(bc_str(record, "status"), "incomplete"))
                s << bc_tr(
                    "A execução pode estar em andamento ou ter sido encerrada sem gravar sua "
                    "conclusão.\n");
            s << bc_tr("\nParâmetros utilizados\n");
            auto *params = bc_get(snapshot, "parameters"),
                 *definitions = bc_get(bc_get(snapshot, "test_definition"), "parameters");
            size_t definition_count = json_object_is_type(definitions, json_type_array)
                                          ? json_object_array_length(definitions)
                                          : 0;
            if (json_object_is_type(params, json_type_object)) {
                json_object_object_foreach(params, key, value) {
                    const char *name = key, *unit = "";
                    for (size_t k = 0; k < definition_count; k++) {
                        auto *d = json_object_array_get_idx(definitions, k);
                        if (!std::strcmp(bc_str(d, "id"), key)) {
                            name = bc_str(d, "label");
                            unit = bc_str(d, "unit");
                            break;
                        }
                    }
                    s << name << ": " << json_object_get_double(value) << " " << unit << "\n";
                }
            }
            auto *cal = bc_get(snapshot, "calibration");
            s << bc_tr("\nCalibração: ")
              << (*bc_str(cal, "physical_id") ? bc_str(cal, "physical_id")
                                              : bc_tr("Sem calibração"))
              << "\n";
            s << bc_tr("\nComponentes no momento do ensaio\n");
            auto *components_used = bc_get(snapshot, "components");
            if (json_object_is_type(components_used, json_type_object)) {
                json_object_object_foreach(components_used, reference, value) {
                    s << reference << ": "
                      << (value ? json_object_get_string(value) : bc_tr("Sem valor")) << "\n";
                }
            }
            s << bc_tr("\nConferências do operador\n");
            for (size_t i = 0; i < json_object_array_length(events); i++) {
                auto *ev = json_object_array_get_idx(events, i);
                std::string type = bc_str(ev, "type");
                if (type == "confirm")
                    s << bc_str(ev, "message") << "\n";
                if (type == "operator_reply") {
                    s << (json_object_get_boolean(bc_get(ev, "accepted")) ? bc_tr("Confirmado")
                                                                          : bc_tr("Recusado"));
                    if (bc_get(ev, "value"))
                        s << ": " << bc_num(ev, "value");
                    auto *acquired = bc_get(ev, "acquisition");
                    if (acquired)
                        s << bc_tr(" · Leitura direta de ") << bc_str(acquired, "instrument");
                    s << "\n\n";
                }
            }
            history_text.text(s.str().c_str());
            history_detail->insert_position(0);
            history_detail->scroll(1, 0);
        } else if (op == "history_delete") {
            history_selected.clear();
            launch("history_list", "");
        } else if (op == "history_export")
            history_note->copy_label(bc_tr("CSV exportado."));
    }
