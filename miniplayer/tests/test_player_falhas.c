/* Testes próprios de falha de alocação do player (M07: T40–T43; M09: T64–T66).
 * Compilar com -Wl,--wrap=malloc (GNU ld, Linux). Reescrito a partir da descrição
 * em docs/relatorio-testes.md. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "musica.h"
#include "player.h"

static int falhar_em; /* falha na N-ésima chamada de malloc a partir de agora (0 = nunca) */
void *__real_malloc(size_t n);
void *__wrap_malloc(size_t n) {
    if (falhar_em > 0 && --falhar_em == 0) {
        return NULL;
    }
    return __real_malloc(n);
}

static t_musica *nova(int id) {
    t_musica *m = musica_criar(id, "t", "a", 1);
    assert(m);
    return m;
}

int main(void) {
    t_musica *A = nova(1), *B = nova(2), *C = nova(3), *D = nova(4);

    /* T40 e T64: player_criar falha em cada malloc (player, 2 pilhas, fila): NULL e sem vazamento */
    int n = 1;
    t_player *criado = NULL;
    while (criado == NULL) {
        falhar_em = n;
        criado = player_criar();
        int ainda_pendente = falhar_em;
        falhar_em = 0;
        if (criado == NULL) {
            n++;
        } else {
            assert(ainda_pendente > 0);      /* terminou sem usar a falha: acabaram as chamadas */
        }
    }
    player_destruir(criado);
    assert(n >= 7);                           /* player + 2x(pilha+lista) + fila+lista */

    /* T41: reproduzir falha ao empilhar a atual: estado intacto */
    t_player *p = player_criar();
    assert(p && player_reproduzir(p, A));
    falhar_em = 1;
    assert(!player_reproduzir(p, B));
    falhar_em = 0;
    assert(player_atual(p) == A && !player_anterior(p) && !player_avancar(p));
    assert(player_reproduzir(p, B) && player_atual(p) == B);   /* funciona na tentativa seguinte */
    player_destruir(p);

    /* T42: idem, com avanço não vazio: o avanço não pode ser perdido */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_reproduzir(p, B) && player_reproduzir(p, C));
    assert(player_anterior(p) && player_atual(p) == B);        /* avanço = C */
    falhar_em = 1;
    assert(!player_reproduzir(p, D));
    falhar_em = 0;
    assert(player_atual(p) == B);
    assert(player_avancar(p) && player_atual(p) == C);
    player_destruir(p);

    /* T43: anterior/avançar falham ao empilhar no destino: nada sai da origem */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_reproduzir(p, B));
    falhar_em = 1;
    assert(!player_anterior(p));
    falhar_em = 0;
    assert(player_atual(p) == B);
    assert(player_anterior(p) && player_atual(p) == A);        /* tentativa seguinte funciona */
    falhar_em = 1;
    assert(!player_avancar(p));
    falhar_em = 0;
    assert(player_atual(p) == A);
    assert(player_avancar(p) && player_atual(p) == B);
    player_destruir(p);

    /* T65: enfileirar falha ao criar o nó: fila, atual e pilhas intactas */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_enfileirar(p, B));
    falhar_em = 1;
    assert(!player_enfileirar(p, C));
    falhar_em = 0;
    assert(player_proxima(p) == B && player_atual(p) == A);
    assert(player_proximo(p) && player_atual(p) == B);
    assert(player_proxima(p) == NULL);                         /* C não entrou */
    player_destruir(p);

    /* T66: próximo falha ao empilhar no histórico, com avanço não vazio: a fila não perde a frente */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_reproduzir(p, B));
    assert(player_anterior(p) && player_atual(p) == A);        /* avanço = B */
    assert(player_enfileirar(p, C));
    falhar_em = 1;
    assert(!player_proximo(p));
    falhar_em = 0;
    assert(player_proxima(p) == C && player_atual(p) == A);    /* frente e atual intactas */
    assert(player_avancar(p) && player_atual(p) == B);         /* avanço intacto */
    assert(player_anterior(p) && player_atual(p) == A);
    assert(player_proximo(p) && player_atual(p) == C);         /* funciona na tentativa seguinte */
    player_destruir(p);

    musica_destruir(A); musica_destruir(B); musica_destruir(C); musica_destruir(D);
    puts("test_player_falhas: OK");
    return 0;
}
