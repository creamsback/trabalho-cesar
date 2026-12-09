/* Demonstração da M10 em duas execuções:
 *   ./build/demo_m10 salvar biblioteca.txt
 *   ./build/demo_m10 carregar biblioteca.txt */
#include <stdio.h>
#include <string.h>
#include "lse.h"
#include "musica.h"
#include "persistencia.h"
#include "player.h"

static int adicionar(t_lse *l, int id, const char *titulo, const char *artista, int duracao) {
    t_musica *m = musica_criar(id, titulo, artista, duracao);
    if (m != NULL && lse_inserir_fim(l, m)) {
        return 1;
    }
    musica_destruir(m);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 3 || (strcmp(argv[1], "salvar") != 0 && strcmp(argv[1], "carregar") != 0)) {
        fprintf(stderr, "uso: %s salvar|carregar <arquivo>\n", argv[0]);
        return 1;
    }

    /* sessão em uso: começa com biblioteca e player vazios */
    t_lse *biblioteca = lse_criar();
    t_player *player = player_criar();
    int ok = biblioteca != NULL && player != NULL;

    if (ok && strcmp(argv[1], "salvar") == 0) {
        ok = adicionar(biblioteca, 1, "Aquarela", "Toquinho", 240)
          && adicionar(biblioteca, 2, "Asa Branca", "Luiz Gonzaga", 180)
          && biblioteca_salvar(biblioteca, argv[2]);
        if (ok) {
            printf("Biblioteca salva em %s\n", argv[2]);
        }
    } else if (ok) {
        /* prepara a nova biblioteca e o novo player ANTES de descartar os antigos */
        t_lse *nova = biblioteca_carregar(argv[2]);
        t_player *novo = nova != NULL ? player_criar() : NULL;
        if (novo == NULL) {
            lse_destruir(nova, musica_destruir);
            ok = 0; /* a sessão antiga continua intacta */
        } else {
            player_destruir(player); /* player antes das músicas */
            lse_destruir(biblioteca, musica_destruir);
            player = novo;
            biblioteca = nova;
            printf("%d musica(s) carregada(s):\n", lse_tamanho(biblioteca));
            lse_percorrer(biblioteca, musica_imprimir);
            ok = biblioteca_salvar(biblioteca, argv[2]); /* salvar ao sair */
        }
    }

    if (!ok) {
        fprintf(stderr, "Erro ao %s %s\n", argv[1], argv[2]);
    }
    player_destruir(player);
    lse_destruir(biblioteca, musica_destruir);
    return ok ? 0 : 1;
}
