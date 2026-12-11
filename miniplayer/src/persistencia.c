#include "persistencia.h"
#include "musica.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEXTO_MAX 79
#define LINHA_MAX 256

/* ---------- validação de texto ---------- */

/* 1 se o texto tem de 1 a 79 bytes e não tem ';', CR ou LF. */
static int texto_valido(const char *texto) {
    size_t tam = strlen(texto);
    if (tam == 0 || tam > TEXTO_MAX) {
        return 0;
    }
    for (size_t i = 0; i < tam; i++) {
        if (texto[i] == ';' || texto[i] == '\r' || texto[i] == '\n') {
            return 0;
        }
    }
    return 1;
}

static int musica_valida(const t_musica *musica) {
    if (musica == NULL || musica->duracao < 0) {
        return 0;
    }
    return texto_valido(musica->titulo) && texto_valido(musica->artista);
}

/* ---------- Etapa A: salvar ---------- */

/* Contexto privado temporário (o callback só recebe a carga).
 * Sequencial, não reentrante e não thread-safe. */
typedef struct contexto {
    FILE *arquivo;
    int erro;
} t_contexto;

static t_contexto contexto;

static void validar_registro(void *carga) {
    if (!musica_valida(carga)) {
        contexto.erro = 1;
    }
}

static void escrever_registro(void *carga) {
    const t_musica *musica = carga;
    if (contexto.erro) {
        return;
    }
    if (fprintf(contexto.arquivo, "%d;%s;%s;%d\n",
                musica->id, musica->titulo, musica->artista, musica->duracao) < 0) {
        contexto.erro = 1;
    }
}

int biblioteca_salvar(const t_lse *biblioteca, const char *caminho) {
    if (biblioteca == NULL || caminho == NULL || caminho[0] == '\0') {
        return 0;
    }

    /* 1) valida tudo antes de abrir com "w" */
    contexto.arquivo = NULL;
    contexto.erro = 0;
    lse_percorrer(biblioteca, validar_registro);
    if (contexto.erro) {
        return 0;
    }

    /* 2) grava */
    FILE *arquivo = fopen(caminho, "w");
    if (arquivo == NULL) {
        return 0;
    }
    contexto.arquivo = arquivo;
    contexto.erro = 0;
    lse_percorrer(biblioteca, escrever_registro);

    int ok = 1;
    if (contexto.erro || ferror(arquivo)) {
        ok = 0;
    }
    if (fclose(arquivo) != 0) {
        ok = 0;
    }
    contexto.arquivo = NULL;
    contexto.erro = 0;
    return ok;
}

/* ---------- Etapa B: carregar ---------- */

/* Lê uma linha com fgetc, sem o '\n' (e sem o '\r' do CRLF).
 * Retorna 1 se leu uma linha, 0 no fim do arquivo e -1 em erro
 * (linha longa, NUL embutido ou erro de leitura). */
static int ler_linha(FILE *arquivo, char *linha) {
    int tam = 0;
    int c = fgetc(arquivo);
    while (c != EOF && c != '\n') {
        if (c == '\0') {
            return -1;
        }
        if (tam >= LINHA_MAX - 1) {
            return -1;
        }
        linha[tam] = (char)c;
        tam++;
        c = fgetc(arquivo);
    }
    if (c == EOF) {
        if (ferror(arquivo)) {
            return -1;
        }
        if (tam == 0) {
            return 0;
        }
    }
    if (tam > 0 && linha[tam - 1] == '\r') {
        tam--;
    }
    linha[tam] = '\0';
    return 1;
}

/* Converte o texto em int: sinal opcional e só dígitos decimais, sem espaços,
 * consumindo o texto inteiro e dentro do intervalo de int. O limite é calculado
 * e o estouro é testado a cada dígito, sem bibliotecas de limites nem de erro. */
static int converter_int(const char *texto, int *valor) {
    int negativo = 0;
    size_t i = 0;
    if (texto[0] == '-') {
        negativo = 1;
        i = 1;
    } else if (texto[0] == '+') {
        i = 1;
    }
    if (texto[i] == '\0') {
        return 0;
    }
    unsigned int maximo = ~0u >> 1;             /* INT_MAX */
    if (negativo) {
        maximo++;                               /* módulo de INT_MIN */
    }
    unsigned int acumulado = 0;
    size_t digitos = 0;
    for (; texto[i] != '\0'; i++) {
        if (texto[i] < '0' || texto[i] > '9') {
            return 0;
        }
        unsigned int digito = (unsigned int)(texto[i] - '0');
        digitos++;
        if (digitos > 10 || acumulado > (maximo - digito) / 10) {
            return 0;                           /* mais de 10 dígitos ou fora do intervalo */
        }
        acumulado = acumulado * 10 + digito;
    }
    if (!negativo) {
        *valor = (int)acumulado;
    } else if (acumulado == 0) {
        *valor = 0;
    } else {
        *valor = -(int)(acumulado - 1) - 1;     /* evita overflow em INT_MIN */
    }
    return 1;
}

/* Separa a linha em 4 campos (sem perder campos vazios), valida e cria
 * a música. Retorna NULL se a linha for inválida ou faltar memória. */
static t_musica *interpretar_linha(char *linha) {
    char *campos[4];
    int quantidade = 1;
    campos[0] = linha;
    for (size_t i = 0; linha[i] != '\0'; i++) {
        if (linha[i] == ';') {
            if (quantidade == 4) {
                return NULL;       
            }
            linha[i] = '\0';
            campos[quantidade] = &linha[i + 1];
            quantidade++;
        }
    }
    if (quantidade != 4) {
        return NULL;               
    }

    int id;
    int duracao;
    if (!converter_int(campos[0], &id)) {
        return NULL;
    }
    if (!converter_int(campos[3], &duracao) || duracao < 0) {
        return NULL;
    }
    if (!texto_valido(campos[1]) || !texto_valido(campos[2])) {
        return NULL;
    }
    return musica_criar(id, campos[1], campos[2], duracao);
}

t_lse *biblioteca_carregar(const char *caminho) {
    if (caminho == NULL || caminho[0] == '\0') {
        return NULL;
    }
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        return NULL;
    }
    t_lse *lista = lse_criar();
    if (lista == NULL) {
        fclose(arquivo);
        return NULL;
    }

    char linha[LINHA_MAX];
    int ok = 1;
    int lido = ler_linha(arquivo, linha);
    while (ok && lido == 1) {
        t_musica *musica = interpretar_linha(linha);
        if (musica == NULL) {
            ok = 0;
        } else if (!lse_inserir_fim(lista, musica)) {
            musica_destruir(musica);
            ok = 0;
        } else {
            lido = ler_linha(arquivo, linha);
        }
    }
    if (lido == -1 || ferror(arquivo)) {
        ok = 0;
    }
    if (fclose(arquivo) != 0) {
        ok = 0;
    }
    if (!ok) {
        lse_destruir(lista, musica_destruir);
        return NULL;
    }
    return lista;
}
