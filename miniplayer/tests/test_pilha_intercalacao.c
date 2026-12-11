/* Teste próprio da M06 (T29–T31). Reescrito a partir da descrição em docs/relatorio-testes.md. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "pilha.h"

static int liberadas;
static void liberar(void *carga) { free(carga); liberadas++; }

static int *novo(int v) {
    int *p = malloc(sizeof *p);
    assert(p);
    *p = v;
    return p;
}

int main(void) {
    /* T29: atividade 1 (A, B, C; topo; desempilhar; D) */
    t_pilha *p = pilha_criar();
    assert(p);
    int a = 1, b = 2, c = 3, d = 4;
    assert(pilha_empilhar(p, &a) && pilha_empilhar(p, &b) && pilha_empilhar(p, &c));
    assert(pilha_topo(p) == &c && pilha_topo(p) == &c);
    assert(pilha_desempilhar(p) == &c);
    assert(pilha_empilhar(p, &d));
    assert(pilha_desempilhar(p) == &d);
    assert(pilha_desempilhar(p) == &b);
    assert(pilha_desempilhar(p) == &a);
    assert(pilha_desempilhar(p) == NULL && pilha_topo(p) == NULL);
    pilha_destruir(p, NULL);

    /* T30: 1000 empilhadas, desempilhando 2 a cada 3 */
    enum { N = 1000 };
    static int v[N];
    p = pilha_criar();
    assert(p);
    int empilhadas = 0, restantes = 0;
    for (int i = 0; i < N; i++) {
        v[i] = i;
        assert(pilha_empilhar(p, &v[i]));
        empilhadas++;
        restantes++;
        if (i % 3 == 2) { /* a cada 3 empilhadas, tira 2 (as duas do topo) */
            for (int k = 0; k < 2; k++) {
                int *x = pilha_desempilhar(p);
                assert(x && *x == i - k);
                restantes--;
            }
        }
    }
    assert(empilhadas == N);
    int anterior = N;
    int contados = 0;
    int *x;
    while ((x = pilha_desempilhar(p)) != NULL) {
        assert(*x < anterior); /* ordem decrescente */
        anterior = *x;
        contados++;
    }
    assert(contados == restantes);
    assert(pilha_topo(p) == NULL);
    pilha_destruir(p, NULL);

    /* T31: 5 cargas no heap, 2 desempilhadas e liberadas, destruir com callback */
    p = pilha_criar();
    assert(p);
    for (int i = 0; i < 5; i++) {
        assert(pilha_empilhar(p, novo(i)));
    }
    for (int i = 0; i < 2; i++) {
        free(pilha_desempilhar(p));
    }
    liberadas = 0;
    pilha_destruir(p, liberar);
    assert(liberadas == 3);

    puts("test_pilha_intercalacao: OK");
    return 0;
}
