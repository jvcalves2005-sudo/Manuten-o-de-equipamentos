#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "entrada.h"

void ler_texto(const char *rotulo, char *destino, int tamanho)
{
    int c;

    printf("%s", rotulo);
    if (fgets(destino, tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
    if (strchr(destino, '\n') != NULL) {
        destino[strcspn(destino, "\n")] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }
    destino[strcspn(destino, "\r")] = '\0';
}

void ler_texto_obrigatorio(const char *rotulo, char *destino, int tamanho)
{
    ler_texto(rotulo, destino, tamanho);
    while (destino[0] == '\0') {
        printf("Campo obrigatorio.\n");
        ler_texto(rotulo, destino, tamanho);
    }
}

int ler_inteiro(const char *rotulo, int minimo, int maximo)
{
    char texto[32];
    char *fim;
    long valor;

    while (1) {
        ler_texto(rotulo, texto, sizeof(texto));
        valor = strtol(texto, &fim, 10);
        if (texto[0] != '\0' && *fim == '\0' && valor >= minimo && valor <= maximo) {
            return (int) valor;
        }
        printf("Digite um numero de %d a %d.\n", minimo, maximo);
    }
}

Data ler_data(const char *rotulo)
{
    char texto[32];
    Data d;

    while (1) {
        ler_texto(rotulo, texto, sizeof(texto));
        if (texto[0] == '\0') {
            return DATA_VAZIA;
        }
        if (sscanf(texto, "%d/%d/%d", &d.dia, &d.mes, &d.ano) == 3 && data_valida(d)) {
            return d;
        }
        printf("Data invalida. Use o formato dd/mm/aaaa.\n");
    }
}

Data ler_data_obrigatoria(const char *rotulo)
{
    Data d = ler_data(rotulo);

    while (d.ano == 0) {
        printf("Campo obrigatorio.\n");
        d = ler_data(rotulo);
    }
    return d;
}

Data data_de_hoje(void)
{
    time_t agora = time(NULL);
    struct tm *t = localtime(&agora);
    Data hoje;

    hoje.dia = t->tm_mday;
    hoje.mes = t->tm_mon + 1;
    hoje.ano = t->tm_year + 1900;
    return hoje;
}

void pausar(void)
{
    char lixo[8];
    ler_texto("\nPressione Enter para continuar...", lixo, sizeof(lixo));
}
