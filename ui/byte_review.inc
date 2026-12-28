    // Comparação somente de leitura. O exemplo nunca usa o transporte nem altera o registro.
    Dialog *review_dialog = nullptr;
    Fl_Text_Buffer review_text;
    Fl_Text_Display *review_view = nullptr;
    Fl_Box *review_title = nullptr, *review_cause = nullptr, *review_source = nullptr,
           *review_key = nullptr;
    Choice *review_language = nullptr, *example_mask = nullptr;
    Button *review_close = nullptr, *review_results = nullptr, *review_history = nullptr,
           *review_manual = nullptr, *review_lab = nullptr, *review_example = nullptr;
    json_object *manual_check = nullptr, *review_data = nullptr;
    bool review_demo = false;

    const char *review_tr(const char *pt, const char *en, const char *es) const {
        return review_language->value() == 1 ? en : review_language->value() == 2 ? es : pt;
    }

    static bool has_byte_result(json_object *record) {
        if (bc_get(record, "byte_summary") ||
            json_object_get_boolean(bc_get(record, "byte_comparison")))
            return true;
        auto *events = bc_get(record, "events");
        if (json_object_is_type(events, json_type_array))
            for (size_t i = 0; i < json_object_array_length(events); i++)
                if (json_object_get_boolean(
                        bc_get(json_object_array_get_idx(events, i), "byte_comparison")))
                    return true;
        return false;
    }

    std::string review_reason(json_object *event) const {
        auto tr = [this](auto... s) {
            return review_tr(s...);
        };
        json_object *valid = nullptr;
        if (json_object_object_get_ex(event, "communication_valid", &valid) &&
            (!json_object_is_type(valid, json_type_boolean) || !json_object_get_boolean(valid)))
            return tr("A comunicação não produziu uma resposta válida.",
                      "Invalid protocol response.",
                      "La comunicación no produjo una respuesta válida.");
        if (json_object_object_get_ex(event, "mask_bytes", nullptr) && !bc_get(event, "mask_bytes"))
            return tr("Máscara nula. Escolha os bits ou omita a máscara para comparar todos.",
                      "Null mask. Choose bits or omit the mask to compare all bits.",
                      "Máscara nula. Elige bits u omite la máscara para comparar todos.");
        bc_byte_review data;
        if (!bc_review_bytes(event, &data))
            return tr("Dados ou máscara incompletos. Confira o critério salvo.",
                      "Incomplete data or mask. Review the saved rule.",
                      "Datos o máscara incompletos. Revisa el criterio guardado.");
        if (!data.considered)
            return tr("A máscara não selecionou nenhum bit. Revise o critério.",
                      "The mask selected no bits. Review the rule.",
                      "La máscara no seleccionó ningún bit. Revisa el criterio.");
        std::ostringstream s;
        if (data.differences)
            s << "Byte " << data.first_byte + 1 << ", bit " << data.first_bit
              << tr(" difere. ", " differs. ", " distinto. ")
              << tr("Bits divergentes: ", "Different bits: ", "Bits distintos: ")
              << data.differences << " / " << data.considered << ".";
        else {
            s << data.considered << tr(" bits conferem.", " bits match.", " bits coinciden.");
            if (data.ignored)
                s << tr(" Diferenças fora da máscara: ", " Outside mask: ",
                        " Diferencias fuera de la máscara: ")
                  << data.ignored << ".";
        }
        return s.str();
    }

    const char *review_verdict(const std::string &v) const {
        if (v == "fail")
            return review_tr("Comparação reprovada", "Comparison failed", "Comparación fallida");
        if (v == "pass")
            return review_tr("Comparação aprovada", "Comparison passed", "Comparación aprobada");
        return review_tr("Comparação inconclusiva", "Inconclusive comparison",
                         "Comparación no concluyente");
    }

    void review_rows(std::ostringstream &s, json_object *event) const {
        auto *step = bc_str(event, "step_id");
        if (*step)
            s << review_tr("Etapa ", "Step ", "Paso ") << step << "\n";
        const auto *name = bc_str(event, "label");
        if (*name)
            s << name << "   ·   " << review_verdict(bc_str(event, "verdict")) << "\n";
        bc_byte_review data{};
        bool valid = bc_review_bytes(event, &data);
        if (!valid)
            s << review_reason(event) << "\n\n";
        else
            s << review_tr("Bits considerados", "Compared bits", "Bits comparados") << "    "
              << data.considered << " / " << data.count * 8 << "    ·    "
              << review_tr("Divergentes", "Different", "Distintos") << "    " << data.differences
              << "\n\n";
        constexpr size_t columns = 12;
        for (size_t offset = 0; offset < data.count; offset += columns) {
            const size_t end = std::min(offset + columns, data.count);
            auto row = [&](const char *title, auto value) {
                s << title;
                for (size_t i = offset; i < end; i++) {
                    char hex[8];
                    std::snprintf(hex, sizeof hex, "  %02X", static_cast<unsigned>(value(i)));
                    s << hex;
                }
                s << "\n";
            };
            if (data.count > columns)
                s << "Bytes " << offset + 1 << " – " << end << "\n";
            row(review_tr("Esperado    ", "Expected    ", "Esperado    "), [&](size_t i) {
                return data.expected[i];
            });
            row(review_tr("Recebido    ", "Received    ", "Recibido    "), [&](size_t i) {
                return data.received[i];
            });
            if (!valid) {
                s << review_tr("Máscara       indisponível", "Mask          unavailable",
                               "Máscara       no disponible")
                  << "\n\n";
                continue;
            }
            row(review_tr("Máscara     ", "Mask        ", "Máscara     "), [&](size_t i) {
                return data.mask[i];
            });
            row(review_tr("Diferença   ", "Difference  ", "Diferencia  "), [&](size_t i) {
                return (data.expected[i] ^ data.received[i]) & data.mask[i];
            });
            if (data.ignored)
                row(review_tr("Ignorado    ", "Ignored     ", "Ignorado    "), [&](size_t i) {
                    return (data.expected[i] ^ data.received[i]) & ~data.mask[i];
                });
            s << "\n";
        }
        if (json_object_is_type(bc_get(event, "communication_valid"), json_type_boolean) &&
            json_object_get_boolean(bc_get(event, "communication_valid")))
            s << review_tr("Comunicação   Resposta recebida", "Communication   Response received",
                           "Comunicación   Respuesta recibida")
              << "\n";
        s << "\n";
    }

    void update_review() {
        if (review_demo) {
            json_object_put(review_data);
            review_data = json_tokener_parse(
                R"({"byte_comparison":true,"expected_bytes":"12 22","received_bytes":"12 23","communication_valid":true})");
            const char *masks[] = {"FF FF", "FF FE", "00 00"};
            int mask = std::clamp(example_mask->value(), 0, 3);
            json_object_object_add(review_data, "mask_bytes",
                                   mask == 3 ? nullptr : json_object_new_string(masks[mask]));
            if (mask >= 2)
                json_object_object_add(review_data, "step_id", json_object_new_string("1"));
            bc_assess(review_data);
        }
        auto tr = [this](auto... s) {
            return review_tr(s...);
        };
        const bool partial = json_object_get_boolean(bc_get(review_data, "events_truncated"));
        auto *events = bc_get(review_data, "events");
        json_object *summary = bc_get(review_data, "byte_summary");
        json_object *main = nullptr;
        std::ostringstream rows;
        auto append = [&](json_object *event) {
            if (!json_object_get_boolean(bc_get(event, "byte_comparison")))
                return;
            std::string v = bc_str(event, "verdict");
            if (summary) {
                // A etapa decisiva pode ter sido omitida, mesmo havendo outro resultado igual.
                const char *step = bc_str(summary, "step_id");
                if (!main && v == bc_str(summary, "verdict") &&
                    (!*step || !strcmp(step, bc_str(event, "step_id"))))
                    main = event;
            } else if (!main || v == "fail" ||
                       (!strcmp(bc_str(main, "verdict"), "pass") && v != "pass"))
                main = event;
            review_rows(rows, event);
        };
        if (partial)
            rows << tr("Histórico parcial. Alguns detalhes foram omitidos.",
                       "Partial history. Some details are missing.",
                       "Historial parcial. Faltan algunos detalles.")
                 << "\n\n";
        if (json_object_is_type(events, json_type_array)) {
            for (size_t i = 0; i < json_object_array_length(events); i++)
                append(json_object_array_get_idx(events, i));
        } else
            append(review_data);
        if (!main && summary && *bc_str(summary, "step_id"))
            rows << tr("Etapa ", "Step ", "Paso ") << bc_str(summary, "step_id") << "\n";
        std::string v = bc_str(summary ? summary : main, "verdict");
        review_title->copy_label(review_verdict(v));
        review_title->labelcolor(v == "fail" ? p.danger : v == "pass" ? p.accent : p.violet);
        review_cause->copy_label(main ? review_reason(main).c_str() : bc_str(summary, "criterion"));
        review_source->copy_label(
            review_demo ? tr("SIMULAÇÃO    ·    Máscara", "SIMULATION    ·    Mask",
                             "SIMULACIÓN    ·    Máscara")
                        : tr("CRITÉRIOS    ·    Somente leitura", "CRITERIA    ·    Read only",
                             "CRITERIOS    ·    Solo lectura"));
        review_source->labelcolor(p.violet);
        review_key->copy_label(
            tr("A máscara seleciona os bits comparados. FF inclui os oito. FE ignora o bit 0, à "
               "direita.",
               "The mask selects bits. FF includes all eight. FE ignores bit 0 on the right.",
               "La máscara selecciona los bits. FF incluye los ocho. FE ignora el bit 0, a la "
               "derecha."));
        if (review_demo && v == "none")
            review_key->copy_label(tr(
                "Etapa 1 interrompida. Escolha outra máscara para conferir a regra sem repetir a "
                "leitura.",
                "Step 1 stopped. Change the mask to check the rule without taking another reading.",
                "Paso 1 interrumpido. Cambia la máscara para comprobar la regla sin repetir la "
                "lectura."));
        review_close->copy_label(tr("Fechar", "Close", "Cerrar"));
        review_text.text(rows.str().c_str());
        review_view->insert_position(0);
        review_view->scroll(1, 0);
    }

    void show_review(json_object *data, bool example = false) {
        if (busy || running || (!example && !has_byte_result(data)))
            return;
        json_object_put(review_data);
        review_data = json_object_get(data);
        review_demo = example;
        if (example) {
            example_mask->show();
            example_mask->value(0);
        } else
            example_mask->hide();
        skin(review_dialog);
        update_review();
        review_dialog->on_layout();
        review_dialog->show();
        if (example)
            example_mask->take_focus();
        else
            review_view->take_focus();
    }

    void make_review() {
        review_dialog = new Dialog(710, 510, "BPCB");
        review_dialog->minw = 610;
        review_dialog->minh = 445;
        review_dialog->size_range(610, 445);
        review_dialog->set_modal();
        review_source = label("", 13, true);
        review_title = label("", 25, true);
        review_cause = label("", 15);
        review_key = label("", 13);
        example_mask = new Choice();
        example_mask->add("FF FF|FF FE|00 00|null");
        review_language = new Choice();
        review_language->add("PT-BR|EN|ES");
        review_language->value(static_cast<int>(bc_language_current()));
        for (auto *choice : {example_mask, review_language})
            choice->callback(
                [](Fl_Widget *, void *ctx) {
                    static_cast<App *>(ctx)->update_review();
                },
                this);
        review_view = display(review_text);
        review_view->textfont(FL_COURIER);
        review_view->box(input_box);
        review_close = new Button(bc_tr("Fechar"), 1);
        review_close->callback(
            [](Fl_Widget *, void *ctx) {
                static_cast<App *>(ctx)->review_dialog->on_close();
            },
            this);
        review_dialog->on_close = [this] {
            review_dialog->hide();
            review_text.text("");
            json_object_put(review_data);
            review_data = nullptr;
        };
        review_dialog->on_layout = [this] {
            const int w = review_dialog->w(), h = review_dialog->h();
            rect(review_source, 24, 17, 211, 32);
            rect(example_mask, 244, 17, 126, 32);
            rect(review_language, w - 126, 17, 102, 32);
            rect(review_title, 24, 60, w - 48, 38);
            rect(review_cause, 24, 100, w - 48, 42);
            rect(review_view, 24, 154, w - 48, h - 267);
            rect(review_key, 24, h - 109, w - 48, 48);
            rect(review_close, w - 159, h - 56, 135, 36);
        };
        review_dialog->end();
    }

    void destroy_review() {
        review_view->buffer(nullptr);
        delete review_dialog;
        json_object_put(review_data);
        json_object_put(manual_check);
    }
