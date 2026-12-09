#ifndef MINIPLAYER_H
#define MINIPLAYER_H
#include <stdio.h>

void miniplayer_exibir_apresentacao(void);

/* M11: aplicação textual (menu). Lê comandos de `entrada` e escreve em `saida`.
 * `caminho` é o arquivo da biblioteca (formato M10): se existir, é carregado
 * ao iniciar; ao sair a biblioteca é salva nele.
 * Retorna 0 se encerrou sem erro e 1 se houve falha ao iniciar ou ao salvar. */
int miniplayer_executar(FILE *entrada, FILE *saida, const char *caminho);
#endif
