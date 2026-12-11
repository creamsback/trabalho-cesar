/* Testes próprios do ponteiro `fim` da LSE (M08: T50 e T51). Inclui lse.c para
 * enxergar a representação privada. Reescrito a partir da descrição em
 * docs/relatorio-testes.md. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/lse.c"

/* invariantes: vazia (inicio, fim NULL, tamanho 0); não vazia (fim alcançável,
 * fim->prox NULL, contagem == tamanho); um nó (inicio == fim) */
static void invariantes(const t_lse *l) {
    assert(l && l->tamanho >= 0);
    if (l->tamanho == 0) {
        assert(l->inicio == NULL && l->fim == NULL);
        return;
    }
    assert(l->inicio != NULL && l->fim != NULL);
    int nos = 0;
    const t_elem *ultimo = NULL;
    for (const t_elem *e = l->inicio; e != NULL; e = e->prox) {
        nos++;
        ultimo = e;
        assert(nos <= l->tamanho);            /* sem ciclo nem nós a mais */
    }
    assert(nos == l->tamanho);
    assert(ultimo == l->fim && l->fim->prox == NULL);
    if (l->tamanho == 1) {
        assert(l->inicio == l->fim);
    }
}

static int *novo(int v) {
    int *p = malloc(sizeof *p);
    assert(p);
    *p = v;
    return p;
}

static int cmp_carga(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

int main(void) {
    /* T50: invariantes após cada passo */
    t_lse *l = lse_criar();
    assert(l);
    invariantes(l);
    int a = 1, b = 2, c = 3, d = 4, e = 5, f = 5, g = 9;
    assert(lse_inserir_fim(l, &a)); invariantes(l);            /* vazia -> 1 nó */
    assert(lse_remover_inicio(l) == &a); invariantes(l);       /* remover o único */
    assert(lse_inserir_inicio(l, &b)); invariantes(l);         /* inserir início em vazia */
    assert(lse_inserir_fim(l, &c) && lse_inserir_fim(l, &d)); invariantes(l);
    assert(lse_remover(l, &d, cmp_carga) == &d); invariantes(l);  /* remover o último */
    assert(l->fim->carga == &c);
    assert(lse_remover_inicio(l) == &b); invariantes(l);       /* remover o primeiro */
    assert(lse_remover_inicio(l) == &c); invariantes(l);
    assert(l->inicio == NULL && l->fim == NULL);
    assert(lse_inserir_ordenado(l, &e, cmp_carga)); invariantes(l);   /* ordenado em vazia */
    assert(lse_inserir_ordenado(l, &g, cmp_carga)); invariantes(l);   /* no final */
    assert(l->fim->carga == &g);
    assert(lse_inserir_ordenado(l, &f, cmp_carga)); invariantes(l);   /* empate: depois do igual */
    lse_destruir(l, NULL);

    /* T51: sequência aleatória: 200 listas x 500 operações */
    srand(7);
    for (int k = 0; k < 200; k++) {
        l = lse_criar();
        assert(l);
        for (int op = 0; op < 500; op++) {
            int v = rand() % 50;
            int sorteio = rand() % 5;
            if (sorteio == 0) {
                assert(lse_inserir_inicio(l, novo(v)));
            } else if (sorteio == 1) {
                assert(lse_inserir_fim(l, novo(v)));
            } else if (sorteio == 2) {
                assert(lse_inserir_ordenado(l, novo(v), cmp_carga));
            } else if (sorteio == 3) {
                free(lse_remover_inicio(l));
            } else {
                free(lse_remover(l, &v, cmp_carga));
            }
            invariantes(l);
        }
        lse_destruir(l, free);
    }
    puts("test_lse_fim: OK");
    return 0;
}
