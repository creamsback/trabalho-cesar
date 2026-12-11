#include "miniplayer.h"
#include <stdlib.h>
#include <string.h>
#include "lse.h"
#include "musica.h"
#include "persistencia.h"
#include "player.h"

#define LINHA_MAX 256
#define TEXTO_MAX 79

void miniplayer_exibir_apresentacao(void) {
    puts("MiniPlayer — projeto progressivo ICC002");
    puts("Estado atual: M01-M11 (musica, lista encadeada, pilha, fila, player, persistencia e menu).");
    puts("Testes: make test test_missoes test_m11_proprio");
}

/* ---------- sessão: a biblioteca possui as músicas; o player só as referencia ---------- */

typedef struct sessao {
    t_lse *biblioteca;
    t_player *player;
    FILE *entrada;
    FILE *saida;
} t_sessao;

/* ---------- contexto privado dos percursos (lse_percorrer só entrega a carga) ---------- */

static struct {
    int alvo;            /* posição procurada (1..n) ou id procurado */
    int atual;           /* posição corrente durante o percurso */
    int encontrados;
    const t_musica *primeira;
    t_musica *na_posicao;
    const t_musica *marcada;
    FILE *saida;
} ctx;

static void ctx_zerar(FILE *saida) {
    memset(&ctx, 0, sizeof ctx);
    ctx.saida = saida;
}

static void visita_posicao(void *carga) {
    ctx.atual++;
    if (ctx.atual == ctx.alvo) {
        ctx.na_posicao = carga;
    }
}

static void visita_id(void *carga) {
    t_musica *m = carga;
    ctx.atual++;
    if (m->id == ctx.alvo) {
        if (ctx.encontrados == 0) {
            ctx.primeira = m;
            ctx.na_posicao = m;
            ctx.encontrados = ctx.atual; /* guarda a posição da primeira */
        }
    }
}

static int contar_id_total;
static void visita_contar(void *carga) {
    const t_musica *m = carga;
    if (m->id == ctx.alvo) {
        contar_id_total++;
    }
}

static void visita_listar(void *carga) {
    const t_musica *m = carga;
    ctx.atual++;
    fprintf(ctx.saida, "%3d) id=%d | %s | %s | %d s%s\n", ctx.atual, m->id, m->titulo,
            m->artista, m->duracao, m == ctx.marcada ? "  <- tocando" : "");
}

static t_musica *musica_na_posicao(const t_lse *l, int pos) {
    if (pos < 1 || pos > lse_tamanho(l)) {
        return NULL;
    }
    ctx_zerar(NULL);
    ctx.alvo = pos;
    lse_percorrer(l, visita_posicao);
    return ctx.na_posicao;
}

static int existe_id(const t_lse *l, int id) {
    ctx_zerar(NULL);
    ctx.alvo = id;
    contar_id_total = 0;
    lse_percorrer(l, visita_contar);
    return contar_id_total;
}

/* ---------- entrada ---------- */

/* 1 = linha lida (sem \n/\r), 0 = fim da entrada, -1 = linha longa demais (descartada). */
static int ler_linha(FILE *in, char *buf) {
    if (fgets(buf, LINHA_MAX, in) == NULL) {
        return 0;
    }
    size_t n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\n') {
        buf[--n] = '\0';
    } else if (!feof(in)) {
        int c;
        while ((c = fgetc(in)) != EOF && c != '\n') {
        }
        return -1;
    }
    if (n > 0 && buf[n - 1] == '\r') {
        buf[n - 1] = '\0';
    }
    return 1;
}

/* inteiro decimal com sinal opcional, só dígitos, dentro do intervalo de int
 * (mesma regra do formato M10; sem bibliotecas de limites nem de erro) */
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

/* Pergunta e lê um inteiro. Retorna 1 ok, 0 entrada inválida, -1 fim da entrada. */
static int pedir_int(t_sessao *s, const char *pergunta, int *valor) {
    char buf[LINHA_MAX];
    fprintf(s->saida, "%s: ", pergunta);
    int r = ler_linha(s->entrada, buf);
    if (r == 0) {
        return -1;
    }
    if (r < 0 || !converter_int(buf, valor)) {
        fputs("Valor inválido.\n", s->saida);
        return 0;
    }
    return 1;
}

static int texto_valido(const char *t) {
    size_t n = strlen(t);
    if (n == 0 || n > TEXTO_MAX) {
        return 0;
    }
    return strchr(t, ';') == NULL;
}

/* Pergunta e lê um texto (1 a 79 bytes, sem ';'). Retorna 1 ok, 0 inválido, -1 fim. */
static int pedir_texto(t_sessao *s, const char *pergunta, char *destino) {
    char buf[LINHA_MAX];
    fprintf(s->saida, "%s: ", pergunta);
    int r = ler_linha(s->entrada, buf);
    if (r == 0) {
        return -1;
    }
    if (r < 0 || !texto_valido(buf)) {
        fputs("Texto inválido (1 a 79 bytes, sem ';').\n", s->saida);
        return 0;
    }
    strcpy(destino, buf);
    return 1;
}

/* Lê um caminho; linha vazia usa o padrão. Retorna 1 ok, 0 inválido, -1 fim. */
static int pedir_caminho(t_sessao *s, const char *padrao, char *destino) {
    char buf[LINHA_MAX];
    fprintf(s->saida, "Arquivo [%s]: ", padrao);
    int r = ler_linha(s->entrada, buf);
    if (r == 0) {
        return -1;
    }
    if (r < 0) {
        fputs("Caminho longo demais.\n", s->saida);
        return 0;
    }
    strcpy(destino, buf[0] == '\0' ? padrao : buf);
    return 1;
}

/* ---------- comandos ---------- */

static void cmd_cadastrar(t_sessao *s) {
    int id, duracao;
    char titulo[LINHA_MAX], artista[LINHA_MAX];
    if (pedir_int(s, "ID", &id) != 1) {
        return;
    }
    if (existe_id(s->biblioteca, id) > 0) {
        fprintf(s->saida, "Já existe música com ID %d. Cadastro cancelado.\n", id);
        return;
    }
    if (pedir_texto(s, "Título", titulo) != 1 || pedir_texto(s, "Artista", artista) != 1) {
        return;
    }
    if (pedir_int(s, "Duração (s)", &duracao) != 1) {
        return;
    }
    if (duracao < 0) {
        fputs("A duração não pode ser negativa.\n", s->saida);
        return;
    }
    t_musica *m = musica_criar(id, titulo, artista, duracao);
    if (m == NULL) {
        fputs("Sem memória para criar a música.\n", s->saida);
        return;
    }
    if (!lse_inserir_fim(s->biblioteca, m)) {
        musica_destruir(m);
        fputs("Sem memória para inserir na biblioteca.\n", s->saida);
        return;
    }
    fprintf(s->saida, "Cadastrada na posição %d.\n", lse_tamanho(s->biblioteca));
}

static void cmd_listar(t_sessao *s) {
    if (lse_tamanho(s->biblioteca) == 0) {
        fputs("Biblioteca vazia.\n", s->saida);
        return;
    }
    ctx_zerar(s->saida);
    ctx.marcada = player_atual(s->player);
    lse_percorrer(s->biblioteca, visita_listar);
}

static void cmd_buscar(t_sessao *s) {
    int id;
    if (pedir_int(s, "ID", &id) != 1) {
        return;
    }
    ctx_zerar(NULL);
    ctx.alvo = id;
    lse_percorrer(s->biblioteca, visita_id);
    if (ctx.primeira == NULL) {
        fputs("Música não encontrada.\n", s->saida);
        return;
    }
    const t_musica *m = ctx.primeira;
    int pos = ctx.encontrados;
    fprintf(s->saida, "Posição %d: id=%d | %s | %s | %d s\n", pos, m->id, m->titulo,
            m->artista, m->duracao);
    int total = existe_id(s->biblioteca, id);
    if (total > 1) {
        fprintf(s->saida, "Atenção: há %d músicas com o ID %d; esta é a primeira. "
                          "Use a posição para distinguir.\n", total, id);
    }
}

/* Pede uma posição e devolve a música (NULL se inválida ou fim da entrada). */
static t_musica *pedir_musica(t_sessao *s) {
    int pos;
    if (pedir_int(s, "Posição na biblioteca", &pos) != 1) {
        return NULL;
    }
    t_musica *m = musica_na_posicao(s->biblioteca, pos);
    if (m == NULL) {
        fputs("Posição inexistente.\n", s->saida);
    }
    return m;
}

static void mostrar_musica(t_sessao *s, const char *rotulo, const t_musica *m) {
    if (m == NULL) {
        fprintf(s->saida, "%s: nenhuma.\n", rotulo);
    } else {
        fprintf(s->saida, "%s: id=%d | %s | %s | %d s\n", rotulo, m->id, m->titulo,
                m->artista, m->duracao);
    }
}

static void cmd_selecionar(t_sessao *s) {
    t_musica *m = pedir_musica(s);
    if (m == NULL) {
        return;
    }
    if (player_reproduzir(s->player, m)) {
        mostrar_musica(s, "Tocando", m);
    } else {
        fputs("Não foi possível selecionar (sem memória). Nada mudou.\n", s->saida);
    }
}

static void cmd_enfileirar(t_sessao *s) {
    t_musica *m = pedir_musica(s);
    if (m == NULL) {
        return;
    }
    if (player_enfileirar(s->player, m)) {
        fprintf(s->saida, "Enfileirada: %s.\n", m->titulo);
    } else {
        fputs("Não foi possível enfileirar (sem memória).\n", s->saida);
    }
}

static void cmd_proximo(t_sessao *s) {
    if (player_proxima(s->player) == NULL) {
        fputs("A fila está vazia.\n", s->saida);
    } else if (player_proximo(s->player)) {
        mostrar_musica(s, "Tocando", player_atual(s->player));
    } else {
        fputs("Não foi possível avançar a fila (sem memória). Nada mudou.\n", s->saida);
    }
}

static void cmd_anterior(t_sessao *s) {
    if (player_anterior(s->player)) {
        mostrar_musica(s, "Tocando", player_atual(s->player));
    } else {
        fputs("Não há música anterior.\n", s->saida);
    }
}

static void cmd_avancar(t_sessao *s) {
    if (player_avancar(s->player)) {
        mostrar_musica(s, "Tocando", player_atual(s->player));
    } else {
        fputs("Não há música para avançar.\n", s->saida);
    }
}

static int cmd_salvar(t_sessao *s, const char *padrao) {
    char caminho[LINHA_MAX];
    if (pedir_caminho(s, padrao, caminho) != 1) {
        return 0;
    }
    if (biblioteca_salvar(s->biblioteca, caminho)) {
        fprintf(s->saida, "Biblioteca salva em %s (%d música(s)).\n", caminho,
                lse_tamanho(s->biblioteca));
        return 1;
    }
    fprintf(s->saida, "Erro ao salvar em %s.\n", caminho);
    return 0;
}

/* Prepara a nova biblioteca e o novo player antes de descartar os antigos. */
static int trocar_biblioteca(t_sessao *s, const char *caminho) {
    t_lse *nova = biblioteca_carregar(caminho);
    if (nova == NULL) {
        return 0;
    }
    t_player *novo = player_criar();
    if (novo == NULL) {
        lse_destruir(nova, musica_destruir);
        return 0;
    }
    player_destruir(s->player);                 /* player antes das músicas */
    lse_destruir(s->biblioteca, musica_destruir);
    s->player = novo;
    s->biblioteca = nova;
    return 1;
}

static void cmd_carregar(t_sessao *s, const char *padrao) {
    char caminho[LINHA_MAX];
    if (pedir_caminho(s, padrao, caminho) != 1) {
        return;
    }
    if (trocar_biblioteca(s, caminho)) {
        fprintf(s->saida, "%d música(s) carregada(s) de %s. Player reiniciado "
                          "(fila e histórico não são persistidos).\n",
                lse_tamanho(s->biblioteca), caminho);
    } else {
        fprintf(s->saida, "Não foi possível carregar %s (inexistente, inválido ou sem memória). "
                          "A sessão atual foi mantida.\n", caminho);
    }
}

static void menu(FILE *saida) {
    fputs("\n=== MiniPlayer ===\n"
          " 1 Cadastrar música      2 Listar            3 Buscar por ID\n"
          " 4 Selecionar (tocar)    5 Música atual      6 Enfileirar\n"
          " 7 Ver próxima da fila   8 Próximo (fila)    9 Anterior\n"
          "10 Avançar              11 Salvar           12 Carregar\n"
          " 0 Sair\n"
          "Opção: ", saida);
}

int miniplayer_executar(FILE *entrada, FILE *saida, const char *caminho) {
    if (entrada == NULL || saida == NULL || caminho == NULL || caminho[0] == '\0') {
        return 1;
    }
    t_sessao s = {lse_criar(), player_criar(), entrada, saida};
    if (s.biblioteca == NULL || s.player == NULL) {
        fputs("Sem memória para iniciar.\n", saida);
        player_destruir(s.player);
        lse_destruir(s.biblioteca, musica_destruir);
        return 1;
    }

    /* Carrega o arquivo padrão, se existir. Se existir e for inválido, não o
     * sobrescrevemos ao sair. */
    int salvar_ao_sair = 1;
    FILE *teste = fopen(caminho, "r");
    if (teste != NULL) {
        fclose(teste);
        if (trocar_biblioteca(&s, caminho)) {
            fprintf(saida, "%d música(s) carregada(s) de %s.\n", lse_tamanho(s.biblioteca), caminho);
        } else {
            fprintf(saida, "Aviso: %s existe mas não pôde ser carregado. Sessão vazia; "
                           "ele NÃO será sobrescrito ao sair (use Salvar com outro nome).\n", caminho);
            salvar_ao_sair = 0;
        }
    }

    char buf[LINHA_MAX];
    int opcao = -1;
    while (opcao != 0) {
        menu(saida);
        int r = ler_linha(entrada, buf);
        if (r == 0) {
            fputs("\n(fim da entrada)\n", saida);
            opcao = 0;
        } else if (r < 0 || !converter_int(buf, &opcao)) {
            fputs("Opção inválida.\n", saida);
            opcao = -1;
        } else if (opcao == 1) {
            cmd_cadastrar(&s);
        } else if (opcao == 2) {
            cmd_listar(&s);
        } else if (opcao == 3) {
            cmd_buscar(&s);
        } else if (opcao == 4) {
            cmd_selecionar(&s);
        } else if (opcao == 5) {
            mostrar_musica(&s, "Atual", player_atual(s.player));
        } else if (opcao == 6) {
            cmd_enfileirar(&s);
        } else if (opcao == 7) {
            mostrar_musica(&s, "Próxima da fila", player_proxima(s.player));
        } else if (opcao == 8) {
            cmd_proximo(&s);
        } else if (opcao == 9) {
            cmd_anterior(&s);
        } else if (opcao == 10) {
            cmd_avancar(&s);
        } else if (opcao == 11) {
            cmd_salvar(&s, caminho);
        } else if (opcao == 12) {
            cmd_carregar(&s, caminho);
        } else if (opcao != 0) {
            fputs("Opção inválida.\n", saida);
        }
    }

    int erro = 0;
    if (salvar_ao_sair) {
        if (biblioteca_salvar(s.biblioteca, caminho)) {
            fprintf(saida, "Biblioteca salva em %s.\n", caminho);
        } else {
            fprintf(saida, "ERRO ao salvar a biblioteca em %s.\n", caminho);
            erro = 1;
        }
    }
    player_destruir(s.player);                  /* player antes da biblioteca */
    lse_destruir(s.biblioteca, musica_destruir);
    return erro;
}
