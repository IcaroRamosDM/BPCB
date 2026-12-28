#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { BC_PT_BR, BC_EN, BC_ES } bc_language;

/* A seleção é feita antes de abrir trabalhadores. O catálogo é somente leitura. */
int bc_language_parse(const char *code, bc_language *out);
const char *bc_language_code(bc_language value);
bc_language bc_language_current(void);
void bc_language_start(bc_language value);
void bc_language_environment(void);

/* Use apenas para mensagens próprias, nunca para nomes, identificadores ou arquivos do operador. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format_arg(1)))
#endif
const char *bc_tr(const char *source);

/* Somente textos originais dos exemplos distribuídos têm versões alternativas. */
const char *bc_example_text(const char *package_id, const char *source);

#ifdef __cplusplus
}
#endif
