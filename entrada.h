#ifndef ENTRADA_H
#define ENTRADA_H

#include "ordem_manutencao.h"

void ler_texto(const char *rotulo, char *destino, int tamanho);
void ler_texto_obrigatorio(const char *rotulo, char *destino, int tamanho);
int ler_inteiro(const char *rotulo, int minimo, int maximo);
Data ler_data(const char *rotulo);
Data ler_data_obrigatoria(const char *rotulo);
Data data_de_hoje(void);
void pausar(void);

#endif
