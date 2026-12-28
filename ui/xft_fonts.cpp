#include "xft_fonts.h"
#include <FL/Fl.H>
#include <FL/platform.H>
#include <X11/Xft/Xft.h>
#include <cairo.h>
#include <stdexcept>
#include <vector>

namespace {
    // O FLTK 1.4.5 em X11 mantém um descritor por face e tamanho. A aplicação
    // usa uma única thread gráfica e uma única conexão durante toda a sessão.
    std::vector<XftFont *> fonts;
}

extern "C" XftFont *__real_XftFontOpenPattern(Display *display, FcPattern *pattern);

extern "C" XftFont *__wrap_XftFontOpenPattern(Display *display, FcPattern *pattern) {
    XftFont *font = __real_XftFontOpenPattern(display, pattern);
    if (font && display == fl_display) {
        // A mesma fonte pode voltar com outra referência. Cada abertura exige um fechamento.
        try {
            fonts.push_back(font);
        } catch (...) {
            XftFontClose(display, font);
            throw;
        }
    }
    return font;
}

XftFonts::XftFonts() {
    // O Xft inicializa o Fontconfig. Evite repetir a inicialização na aplicação.
    if (!XftInit(nullptr))
        throw std::runtime_error("Falha ao inicializar as fontes.");
}

XftFonts::~XftFonts() {
    if (fl_display) {
        for (XftFont *font : fonts)
            XftFontClose(fl_display, font);
        fonts.clear();
        fl_close_display();
        fl_display = nullptr;
    }
    // Neste ponto não existem relatórios, superfícies ou threads de trabalho ativos.
    cairo_debug_reset_static_data();
    FcFini();
}
