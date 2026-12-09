# MiniPlayer — ICC002 (2026/2)
Projeto integrador progressivo, em duplas, em C. Reprodução **simulada**.

## Estado atual
Concluídas: **M01** (música), **M02–M05** (LSE completa, incluindo inserção ordenada), **M06** (pilha por composição sobre a LSE), **M07** (`player`: histórico e navegação com duas pilhas), **M08** (fila por composição e ponteiro `fim` na LSE: enfileirar em O(1)), **M09** (fila de reprodução integrada ao `player`) e **M10** (persistência da biblioteca em arquivo texto).
Pendente: integração e testes finais (M11).

## Compilação
`make` e `./build/miniplayer`.

## Testes
```bash
make build/test_musica && ./build/test_musica
make test_m02 test_m03 test_m04 test_m05 test_m06 test_m07 test_m08 test_m09 test_m10
make test_missoes      # todas as missões (M02–M10)
make test_proprios     # testes próprios M06–M10 (ASan/UBSan; inclui falha de malloc, invariantes do fim e persistência)
make test              # testes do kit (musica, lse, pilha, fila)
```

## Persistência (M10)
Formato textual, uma música por linha, sem cabeçalho:
```text
1;Aquarela;Toquinho;240
2;Asa Branca;Luiz Gonzaga;180
```
Campos: `id;titulo;artista;duracao`. Título e artista têm de 1 a 79 bytes, sem `;`, CR ou LF. `id` é int (pode ser negativo) e `duracao` é int ≥ 0. Arquivo vazio = biblioteca vazia. São aceitos LF, CRLF e última linha sem quebra. Qualquer linha inválida faz a carga inteira falhar. Só a biblioteca é salva: fila, histórico e música atual não são persistidos.

Demonstração (duas execuções):
```bash
./build/demo_m10 salvar biblioteca.txt
./build/demo_m10 carregar biblioteca.txt
```

## Contratos
- `void *carga` é genérico; a lista não conhece `t_musica`.
- A lista possui os nós, **não** as cargas, salvo quando `lse_destruir` recebe callback destruidor.
- Remover devolve a carga e libera apenas o nó.
- Pilha e fila reutilizam `lse_*`, sem manipular `t_elem`.
- A LSE guarda `inicio` e `fim` (privados): inserir no fim é O(1); remover o último nó continua O(n).
- `player` usa duas pilhas (histórico e avanço) e uma fila de reprodução, e guarda só referências; nunca libera músicas.
- `player_proximo` consome a fila; `anterior`, `avancar` e `reproduzir` não a tocam.
- Biblioteca possui as músicas; histórico, avanço e fila só as referenciam.
- `biblioteca_salvar` não altera a lista e valida todos os registros antes de abrir o arquivo; retorna 1/0.
- `biblioteca_carregar` devolve uma **nova** lista dona das músicas (liberar com `lse_destruir(lista, musica_destruir)`) ou `NULL` em qualquer erro, sem deixar lista parcial.
- Trocar de biblioteca: carregar a nova e criar o player novo **antes** de descartar os antigos; se algo falhar, a sessão antiga é mantida. Ao sair: salvar e depois destruir o player **antes** da biblioteca.
- Exclusão de músicas ainda não é suportada: uma música referenciada por fila, histórico ou avanço não pode ser liberada enquanto o player existir (pendente).

## Como documentar
Preencher `docs/arquitetura.md`, `docs/contratos.md`, `docs/diario-de-bordo.md` e `docs/relatorio-testes.md` a cada missão. Ver `GUIA_ESTUDANTE.md`.