/* Teste próprio da M11: dirige o menu da aplicação com comandos simulados
 * (fmemopen) e confere saída, estado e arquivo. Cada chamada de
 * miniplayer_executar equivale a uma execução do programa. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "miniplayer.h"

#define ARQ "build/m11_proprio.txt"
#define ARQ_RUIM "build/m11_proprio_ruim.txt"

static char saida[65536];

/* Executa a aplicação com `comandos` como entrada; devolve o retorno e deixa o texto em saida. */
static int rodar(const char *comandos, const char *caminho) {
    FILE *in = fmemopen((void *)comandos, strlen(comandos), "r");
    FILE *out = fmemopen(saida, sizeof saida, "w");
    assert(in && out);
    memset(saida, 0, sizeof saida);
    int r = miniplayer_executar(in, out, caminho);
    fclose(in);
    fclose(out);
    return r;
}

static int tem(const char *trecho) { return strstr(saida, trecho) != NULL; }

static void escrever(const char *caminho, const char *conteudo) {
    FILE *f = fopen(caminho, "wb");
    assert(f && fputs(conteudo, f) >= 0 && fclose(f) == 0);
}

int main(void) {
    remove(ARQ);
    remove(ARQ_RUIM);

    /* 1) estruturas vazias, entradas inválidas e fim da entrada sem "0" */
    assert(rodar("2\n5\n7\n8\n9\n10\n3\n99\nabc\n99999999999\n\n4\n7\n6\n1\n", ARQ) == 0);
    assert(tem("Biblioteca vazia."));
    assert(tem("Atual: nenhuma."));
    assert(tem("Próxima da fila: nenhuma."));
    assert(tem("A fila está vazia."));
    assert(tem("Não há música anterior."));
    assert(tem("Não há música para avançar."));
    assert(tem("Música não encontrada."));
    assert(tem("Opção inválida."));
    assert(tem("Posição inexistente."));
    assert(tem("(fim da entrada)"));
    FILE *f = fopen(ARQ, "r");               /* saiu salvando: arquivo vazio válido */
    assert(f && fgetc(f) == EOF && fclose(f) == 0);

    /* 2) cadastro: limites e duplicata de ID */
    assert(rodar("1\n1\nA\nArtista A\n10\n"
                 "1\n1\nOutra\nX\n5\n"          /* ID repetido */
                 "1\n2\nB;C\nX\n5\n"            /* ';' no título */
                 "1\n3\nC\nX\n-5\n"             /* duração negativa */
                 "1\n4\n\nX\n5\n"               /* título vazio */
                 "1\nx\n"                       /* ID inválido */
                 "1\n-7\nNeg\nArtista Neg\n0\n" /* ID negativo e duração 0 são válidos */
                 "2\n0\n", ARQ) == 0);
    assert(tem("Cadastrada na posição 1."));
    assert(tem("Já existe música com ID 1."));
    assert(tem("Texto inválido"));
    assert(tem("A duração não pode ser negativa."));
    assert(tem("Cadastrada na posição 2."));
    assert(tem("id=-7 | Neg | Artista Neg | 0 s"));
    assert(tem("Biblioteca salva em " ARQ "."));

    /* 3) cenário do enunciado em UMA execução, carregando o arquivo da anterior (A, B etc.) */
    escrever(ARQ, "1;A;Artista A;10\n2;B;Artista B;20\n3;C;Artista C;30\n");
    assert(rodar("4\n1\n"            /* tocar A */
                 "6\n2\n6\n3\n"      /* enfileirar B, C */
                 "7\n8\n9\n7\n10\n9\n8\n10\n7\n5\n2\n0\n", ARQ) == 0);
    assert(tem("3 música(s) carregada(s) de " ARQ "."));
    assert(tem("Próxima da fila: id=2"));                /* B */
    assert(tem("Tocando: id=2 | B"));
    assert(tem("Tocando: id=1 | A"));
    assert(tem("Próxima da fila: id=3"));                /* C continua na fila após anterior */
    assert(tem("Tocando: id=3 | C"));
    assert(tem("Não há música para avançar."));          /* avançar falha no fim */
    assert(tem("Próxima da fila: nenhuma."));            /* fila esvaziada */
    assert(tem("<- tocando"));

    /* 4) IDs duplicados vindos do arquivo: busca avisa, posição distingue */
    escrever(ARQ, "5;Igual;X;1\n5;Igual;Y;2\n");
    assert(rodar("3\n5\n6\n2\n7\n0\n", ARQ) == 0);
    assert(tem("Posição 1: id=5"));
    assert(tem("há 2 músicas com o ID 5"));
    assert(tem("Próxima da fila: id=5 | Igual | Y"));    /* a da posição 2 */

    /* 5) persistência em duas execuções: cadastrar e sair; depois conferir */
    remove(ARQ);
    assert(rodar("1\n10\nPrimeira\nBanda\n100\n1\n11\nSegunda\nBanda\n200\n0\n", ARQ) == 0);
    assert(rodar("2\n0\n", ARQ) == 0);
    assert(tem("1) id=10 | Primeira | Banda | 100 s"));
    assert(tem("2) id=11 | Segunda | Banda | 200 s"));

    /* 6) arquivo inválido ao CARREGAR preserva a sessão (música tocando, fila, histórico) */
    escrever(ARQ_RUIM, "1;ok;ok;1\nlinha quebrada\n");
    assert(rodar("4\n1\n4\n2\n6\n1\n"        /* toca 10, toca 11 (histórico: 10), enfileira 10 */
                 "12\n" ARQ_RUIM "\n"       /* falha */
                 "12\nbuild/nao_existe_m11.txt\n"
                 "5\n7\n9\n2\n0\n", ARQ) == 0);
    assert(tem("Não foi possível carregar " ARQ_RUIM));
    assert(tem("Não foi possível carregar build/nao_existe_m11.txt"));
    assert(tem("A sessão atual foi mantida."));
    assert(tem("Atual: id=11 | Segunda"));               /* intacta */
    assert(tem("Próxima da fila: id=10 | Primeira"));    /* fila intacta */
    assert(tem("Tocando: id=10 | Primeira"));            /* histórico intacto: anterior funciona */

    /* 7) carga válida reinicia o player (fila e histórico não persistem) */
    assert(rodar("4\n1\n6\n2\n12\n\n5\n7\n9\n0\n", ARQ) == 0);
    assert(tem("Player reiniciado"));
    assert(tem("Atual: nenhuma."));
    assert(tem("Próxima da fila: nenhuma."));
    assert(tem("Não há música anterior."));

    /* 8) arquivo inválido ao INICIAR: sessão vazia e o arquivo NÃO é sobrescrito */
    escrever(ARQ_RUIM, "1;ok;ok;1\nlinha quebrada\n");
    assert(rodar("1\n1\nNova\nX\n1\n0\n", ARQ_RUIM) == 0);
    assert(tem("NÃO será sobrescrito"));
    f = fopen(ARQ_RUIM, "r");
    char linha[64];
    assert(f && fgets(linha, sizeof linha, f) && fgets(linha, sizeof linha, f));
    assert(strcmp(linha, "linha quebrada\n") == 0);
    assert(fclose(f) == 0);
    /* mas salvar manualmente em outro arquivo funciona */
    assert(rodar("1\n1\nNova\nX\n1\n11\n" ARQ "\n0\n", ARQ_RUIM) == 0);
    assert(tem("Biblioteca salva em " ARQ " (1 música(s))."));

    /* 9) erro ao salvar na saída é reportado (retorno 1), sem encerrar abruptamente */
    assert(rodar("1\n1\nA\nX\n1\n11\n/dev/full\n0\n", "build/sem_pasta_m11/x.txt") == 1);
    assert(tem("Erro ao salvar em /dev/full."));
    assert(tem("ERRO ao salvar a biblioteca em build/sem_pasta_m11/x.txt."));

    /* 10) argumentos inválidos */
    assert(miniplayer_executar(NULL, stdout, ARQ) == 1);
    assert(miniplayer_executar(stdin, NULL, ARQ) == 1);
    assert(miniplayer_executar(stdin, stdout, NULL) == 1);
    assert(miniplayer_executar(stdin, stdout, "") == 1);

    remove(ARQ);
    remove(ARQ_RUIM);
    puts("test_m11_proprio: OK");
    return 0;
}
