/* Testes próprios do player (M07: T35–T39; M09: T61–T63). Reescrito a partir da
 * descrição em docs/relatorio-testes.md. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "musica.h"
#include "player.h"

static t_musica *nova(int id) {
    t_musica *m = musica_criar(id, "t", "a", 1);
    assert(m);
    return m;
}

int main(void) {
    t_musica *A = nova(1), *B = nova(2), *C = nova(3), *D = nova(4);
    t_player *p;

    /* T35: mesma música em posições diferentes: A,B,A,B e voltar 3 vezes */
    p = player_criar();
    assert(p);
    assert(player_reproduzir(p, A) && player_reproduzir(p, B));
    assert(player_reproduzir(p, A) && player_reproduzir(p, B));
    assert(player_anterior(p) && player_atual(p) == A);
    assert(player_anterior(p) && player_atual(p) == B);
    assert(player_anterior(p) && player_atual(p) == A);
    assert(!player_anterior(p));
    player_destruir(p);

    /* T36: reproduzir a mesma música preserva o avanço */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_reproduzir(p, B));
    assert(player_anterior(p) && player_atual(p) == A);
    assert(player_reproduzir(p, A));
    assert(player_avancar(p) && player_atual(p) == B);
    player_destruir(p);

    /* T37: ramificação: A,B,C; voltar 2; reproduzir D descarta o avanço */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_reproduzir(p, B) && player_reproduzir(p, C));
    assert(player_anterior(p) && player_anterior(p) && player_atual(p) == A);
    assert(player_reproduzir(p, D) && player_atual(p) == D);
    assert(!player_avancar(p));
    assert(player_anterior(p) && player_atual(p) == A);
    assert(player_avancar(p) && player_atual(p) == D);
    player_destruir(p);

    /* T38: músicas no heap continuam válidas depois de destruir o player */
    p = player_criar();
    assert(p && player_reproduzir(p, A) && player_reproduzir(p, B) && player_reproduzir(p, C));
    assert(player_anterior(p) && player_avancar(p));
    player_destruir(p);
    assert(A->id == 1 && B->id == 2 && C->id == 3 && D->id == 4);

    /* T61: duplicatas na fila: B, B, C; próximo x3 */
    p = player_criar();
    assert(p && player_reproduzir(p, A));
    assert(player_enfileirar(p, B) && player_enfileirar(p, B) && player_enfileirar(p, C));
    assert(player_proximo(p) && player_atual(p) == B);   /* A entra no histórico */
    assert(player_proximo(p) && player_atual(p) == B);   /* mesma: só consome */
    assert(player_proximo(p) && player_atual(p) == C);
    assert(player_proxima(p) == NULL && !player_proximo(p));
    assert(player_anterior(p) && player_atual(p) == B);  /* histórico: A, B */
    assert(player_anterior(p) && player_atual(p) == A);
    assert(!player_anterior(p));
    player_destruir(p);

    /* T62: músicas do heap enfileiradas e reproduzidas; destruir o player não as libera */
    p = player_criar();
    assert(p && player_enfileirar(p, A) && player_enfileirar(p, B));
    assert(player_proximo(p) && player_proximo(p) && player_atual(p) == B);
    player_destruir(p);
    assert(A->id == 1 && B->id == 2);

    musica_destruir(A); musica_destruir(B); musica_destruir(C); musica_destruir(D);

    /* T39 e T63: sequências longas (500 músicas) */
    enum { N = 500 };
    t_musica *v[N];
    for (int i = 0; i < N; i++) {
        v[i] = nova(i);
    }
    p = player_criar();                                /* T39: navegar pelo histórico */
    assert(p);
    for (int i = 0; i < N; i++) {
        assert(player_reproduzir(p, v[i]));
    }
    for (int i = N - 2; i >= 0; i--) {
        assert(player_anterior(p) && player_atual(p) == v[i]);
    }
    assert(!player_anterior(p));
    for (int i = 1; i < N; i++) {
        assert(player_avancar(p) && player_atual(p) == v[i]);
    }
    assert(!player_avancar(p));
    player_destruir(p);

    p = player_criar();                                /* T63: fila longa */
    assert(p);
    for (int i = 0; i < N; i++) {
        assert(player_enfileirar(p, v[i]));
    }
    for (int i = 0; i < N; i++) {
        assert(player_proxima(p) == v[i]);
        assert(player_proximo(p) && player_atual(p) == v[i]);   /* ordem FIFO */
    }
    assert(player_proxima(p) == NULL && !player_proximo(p));
    for (int i = N - 2; i >= 0; i--) {                 /* histórico com N-1 entradas */
        assert(player_anterior(p) && player_atual(p) == v[i]);
    }
    assert(!player_anterior(p));
    player_destruir(p);

    for (int i = 0; i < N; i++) {
        musica_destruir(v[i]);
    }
    puts("test_player_proprio: OK");
    return 0;
}
