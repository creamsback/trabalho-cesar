/* Teste próprio da M10: limites do formato, falha de memória e de escrita.
 * Compilar com -Wl,--wrap=malloc (GNU ld, Linux). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lse.h"
#include "musica.h"
#include "persistencia.h"

#define ARQ "build/m10_proprio.txt"

/* falha na N-ésima chamada de malloc (0 = nunca falha) */
static int falhar_em = 0;
void *__real_malloc(size_t n);
void *__wrap_malloc(size_t n) {
    if (falhar_em > 0 && --falhar_em == 0) {
        return NULL;
    }
    return __real_malloc(n);
}

static void escrever(const char *s) {
    FILE *f = fopen(ARQ, "wb");
    assert(f && fputs(s, f) >= 0);
    assert(fclose(f) == 0);
}

static t_lse *uma_musica(int id, const char *titulo, const char *artista, int duracao) {
    t_lse *l = lse_criar();
    t_musica *m = musica_criar(id, titulo, artista, duracao);
    assert(l && m && lse_inserir_fim(l, m));
    return l;
}

int main(void) {
    /* limites: id e duração extremos, textos com 79 bytes */
    char texto[80];
    memset(texto, 'a', 79);
    texto[79] = '\0';
    const int maximo = (int)(~0u >> 1);       /* maior int, calculado */
    const int minimo = -maximo - 1;
    t_lse *l = uma_musica(minimo, texto, texto, maximo);
    assert(biblioteca_salvar(l, ARQ) == 1);
    t_lse *r = biblioteca_carregar(ARQ);
    assert(r && lse_tamanho(r) == 1);
    t_musica *m = lse_primeiro(r);
    assert(m->id == minimo && m->duracao == maximo);
    assert(strcmp(m->titulo, texto) == 0 && strcmp(m->artista, texto) == 0);
    lse_destruir(r, musica_destruir);

    /* fronteiras do intervalo de int escritas à mão no arquivo */
    escrever("2147483647;A;B;2147483647\n-2147483648;C;D;0\n+7;E;F;-0\n");
    r = biblioteca_carregar(ARQ);
    assert(r && lse_tamanho(r) == 3);
    m = lse_primeiro(r);
    assert(m->id == maximo && m->duracao == maximo);
    lse_destruir(r, musica_destruir);
    escrever("2147483648;A;B;1\n");
    assert(biblioteca_carregar(ARQ) == NULL);
    escrever("-2147483649;A;B;1\n");
    assert(biblioteca_carregar(ARQ) == NULL);
    escrever("1;A;B;99999999999\n");
    assert(biblioteca_carregar(ARQ) == NULL);
    escrever("1;A;B;00000000001\n");          /* 11 dígitos: rejeitado, como documentado */
    assert(biblioteca_carregar(ARQ) == NULL);
    escrever("1;A;B;-\n");
    assert(biblioteca_carregar(ARQ) == NULL);

    /* caminho vazio e arquivo com 80 bytes no título */
    assert(biblioteca_salvar(l, "") == 0);
    assert(biblioteca_carregar("") == NULL);
    char linha[128];
    snprintf(linha, sizeof linha, "1;%sa;B;1\n", texto);
    escrever(linha);
    assert(biblioteca_carregar(ARQ) == NULL);

    /* NUL depois de um registro completo também é rejeitado */
    const char nulo[] = "1;A;B;1\0lixo\n";
    FILE *f = fopen(ARQ, "wb");
    assert(f && fwrite(nulo, 1, sizeof nulo - 1, f) == sizeof nulo - 1);
    assert(fclose(f) == 0);
    assert(biblioteca_carregar(ARQ) == NULL);

    /* disco cheio: /dev/full existe no Linux */
    assert(biblioteca_salvar(l, "/dev/full") == 0);
    lse_destruir(l, musica_destruir);

    /* cada malloc da carga falha uma vez: NULL e sem vazamento (ASan) */
    escrever("1;A;B;1\n2;C;D;2\n");
    for (int n = 1; n <= 5; n++) { /* lista, música, nó, música, nó */
        falhar_em = n;
        assert(biblioteca_carregar(ARQ) == NULL);
        assert(falhar_em == 0);
    }
    r = biblioteca_carregar(ARQ);
    assert(r && lse_tamanho(r) == 2);
    lse_destruir(r, musica_destruir);

    assert(remove(ARQ) == 0);
    puts("test_persistencia_proprio: OK");
    return 0;
}
