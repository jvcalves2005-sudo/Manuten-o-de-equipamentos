#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ordem_manutencao.h"

static bool ordem_finalizada(const OrdemManutencao *ordem)
{
    return ordem->situacao == ORDEM_CONCLUIDA || ordem->situacao == ORDEM_CANCELADA;
}

static bool data_vazia(Data d)
{
    return d.ano == 0;
}

static void copiar_texto(char *destino, const char *origem, int tamanho)
{
    strncpy(destino, origem, tamanho - 1);
    destino[tamanho - 1] = '\0';
}

static void data_para_texto(Data d, char *destino)
{
    if (data_vazia(d)) {
        strcpy(destino, "-");
    } else {
        sprintf(destino, "%02d/%02d/%04d", d.dia, d.mes, d.ano);
    }
}

static int posicao_da_ordem(const CadastroOrdens *cad, unsigned int codigo)
{
    int inicio = 0;
    int fim = cad->quantidade - 1;

    while (inicio <= fim) {
        int meio = (inicio + fim) / 2;

        if (cad->itens[meio].codigo == codigo) {
            return meio;
        }
        if (cad->itens[meio].codigo < codigo) {
            inicio = meio + 1;
        } else {
            fim = meio - 1;
        }
    }
    return -1;
}

static bool ampliar_vetor(CadastroOrdens *cad)
{
    int nova_capacidade = cad->capacidade * 2;
    OrdemManutencao *novo = realloc(cad->itens, nova_capacidade * sizeof(OrdemManutencao));

    if (novo == NULL) {
        return false;
    }
    cad->itens = novo;
    cad->capacidade = nova_capacidade;
    return true;
}

static ResultadoOrdem localizar(CadastroOrdens *cad, unsigned int codigo, OrdemManutencao **ordem)
{
    int pos;

    if (cad == NULL) {
        return ORDEM_ERRO_PARAMETRO;
    }
    if (cad->quantidade == 0) {
        return ORDEM_ERRO_VAZIO;
    }
    pos = posicao_da_ordem(cad, codigo);
    if (pos == -1) {
        return ORDEM_ERRO_NAO_ENCONTRADA;
    }
    *ordem = &cad->itens[pos];
    return ORDEM_OK;
}

static void imprimir_linha(const OrdemManutencao *ordem)
{
    char abertura[11], previsao[11], conclusao[11];

    data_para_texto(ordem->data_abertura, abertura);
    data_para_texto(ordem->data_prevista_conclusao, previsao);
    data_para_texto(ordem->data_conclusao, conclusao);
    printf("%-6u %-6u %-10s %-10s %-10s %-15s %.30s\n",
           ordem->codigo, ordem->id_equipamento, abertura, previsao, conclusao,
           ordem_situacao_texto(ordem->situacao), ordem->descricao_problema);
}

static void imprimir_cabecalho(void)
{
    printf("%-6s %-6s %-10s %-10s %-10s %-15s %s\n",
           "Codigo", "Equip", "Abertura", "Previsao", "Conclusao", "Situacao", "Problema");
}

CadastroOrdens *ordens_criar(int capacidade_inicial)
{
    CadastroOrdens *cad = malloc(sizeof(CadastroOrdens));

    if (cad == NULL) {
        return NULL;
    }
    if (capacidade_inicial <= 0) {
        capacidade_inicial = CAPACIDADE_INICIAL_ORDENS;
    }
    cad->itens = malloc(capacidade_inicial * sizeof(OrdemManutencao));
    if (cad->itens == NULL) {
        free(cad);
        return NULL;
    }
    cad->quantidade = 0;
    cad->capacidade = capacidade_inicial;
    cad->proximo_codigo = 1;
    return cad;
}

void ordens_destruir(CadastroOrdens *cad)
{
    if (cad != NULL) {
        free(cad->itens);
        free(cad);
    }
}

ResultadoOrdem ordens_abrir(CadastroOrdens *cad, unsigned int id_equipamento,
                            Data abertura, const char *descricao, Data previsao,
                            unsigned int *codigo_gerado)
{
    OrdemManutencao *nova;

    if (cad == NULL || id_equipamento == 0 || descricao == NULL || descricao[0] == '\0') {
        return ORDEM_ERRO_PARAMETRO;
    }
    if (!data_valida(abertura)) {
        return ORDEM_ERRO_DATA;
    }
    if (!data_vazia(previsao) &&
        (!data_valida(previsao) || data_comparar(previsao, abertura) < 0)) {
        return ORDEM_ERRO_DATA;
    }
    if (cad->quantidade == cad->capacidade && !ampliar_vetor(cad)) {
        return ORDEM_ERRO_MEMORIA;
    }

    nova = &cad->itens[cad->quantidade];
    nova->codigo = cad->proximo_codigo;
    nova->id_equipamento = id_equipamento;
    nova->data_abertura = abertura;
    copiar_texto(nova->descricao_problema, descricao, TAM_DESCRICAO_PROBLEMA);
    nova->data_prevista_conclusao = previsao;
    nova->data_conclusao = DATA_VAZIA;
    nova->situacao = ORDEM_ABERTA;
    nova->observacoes_tecnicas[0] = '\0';

    cad->quantidade++;
    cad->proximo_codigo++;
    if (codigo_gerado != NULL) {
        *codigo_gerado = nova->codigo;
    }
    return ORDEM_OK;
}

ResultadoOrdem ordens_remover(CadastroOrdens *cad, unsigned int codigo)
{
    int pos, i;

    if (cad == NULL) {
        return ORDEM_ERRO_PARAMETRO;
    }
    if (cad->quantidade == 0) {
        return ORDEM_ERRO_VAZIO;
    }
    pos = posicao_da_ordem(cad, codigo);
    if (pos == -1) {
        return ORDEM_ERRO_NAO_ENCONTRADA;
    }
    if (cad->itens[pos].situacao != ORDEM_ABERTA) {
        return ORDEM_ERRO_SITUACAO;
    }

    for (i = pos; i < cad->quantidade - 1; i++) {
        cad->itens[i] = cad->itens[i + 1];
    }
    cad->quantidade--;
    return ORDEM_OK;
}

const OrdemManutencao *ordens_buscar(const CadastroOrdens *cad, unsigned int codigo)
{
    int pos;

    if (cad == NULL || cad->quantidade == 0) {
        return NULL;
    }
    pos = posicao_da_ordem(cad, codigo);
    if (pos == -1) {
        return NULL;
    }
    return &cad->itens[pos];
}

ResultadoOrdem ordens_atualizar_situacao(CadastroOrdens *cad, unsigned int codigo,
                                         SituacaoOrdem nova)
{
    OrdemManutencao *ordem;
    ResultadoOrdem resultado;

    if (nova != ORDEM_ABERTA && nova != ORDEM_EM_ANDAMENTO &&
        nova != ORDEM_AGUARDANDO_PECA && nova != ORDEM_CANCELADA) {
        return ORDEM_ERRO_PARAMETRO;
    }
    resultado = localizar(cad, codigo, &ordem);
    if (resultado != ORDEM_OK) {
        return resultado;
    }
    if (ordem_finalizada(ordem)) {
        return ORDEM_ERRO_SITUACAO;
    }
    ordem->situacao = nova;
    return ORDEM_OK;
}

ResultadoOrdem ordens_concluir(CadastroOrdens *cad, unsigned int codigo,
                               Data conclusao, const char *observacoes)
{
    OrdemManutencao *ordem;
    ResultadoOrdem resultado = localizar(cad, codigo, &ordem);

    if (resultado != ORDEM_OK) {
        return resultado;
    }
    if (ordem_finalizada(ordem)) {
        return ORDEM_ERRO_SITUACAO;
    }
    if (!data_valida(conclusao) || data_comparar(conclusao, ordem->data_abertura) < 0) {
        return ORDEM_ERRO_DATA;
    }
    ordem->data_conclusao = conclusao;
    ordem->situacao = ORDEM_CONCLUIDA;
    if (observacoes != NULL) {
        copiar_texto(ordem->observacoes_tecnicas, observacoes, TAM_OBSERVACOES);
    }
    return ORDEM_OK;
}

ResultadoOrdem ordens_atualizar_observacoes(CadastroOrdens *cad, unsigned int codigo,
                                            const char *texto)
{
    OrdemManutencao *ordem;
    ResultadoOrdem resultado;

    if (texto == NULL) {
        return ORDEM_ERRO_PARAMETRO;
    }
    resultado = localizar(cad, codigo, &ordem);
    if (resultado != ORDEM_OK) {
        return resultado;
    }
    if (ordem_finalizada(ordem)) {
        return ORDEM_ERRO_SITUACAO;
    }
    copiar_texto(ordem->observacoes_tecnicas, texto, TAM_OBSERVACOES);
    return ORDEM_OK;
}

ResultadoOrdem ordens_alterar_previsao(CadastroOrdens *cad, unsigned int codigo,
                                       Data nova_previsao)
{
    OrdemManutencao *ordem;
    ResultadoOrdem resultado = localizar(cad, codigo, &ordem);

    if (resultado != ORDEM_OK) {
        return resultado;
    }
    if (ordem_finalizada(ordem)) {
        return ORDEM_ERRO_SITUACAO;
    }
    if (!data_vazia(nova_previsao) &&
        (!data_valida(nova_previsao) ||
         data_comparar(nova_previsao, ordem->data_abertura) < 0)) {
        return ORDEM_ERRO_DATA;
    }
    ordem->data_prevista_conclusao = nova_previsao;
    return ORDEM_OK;
}

int ordens_listar_todas(const CadastroOrdens *cad)
{
    int i;

    if (cad == NULL || cad->quantidade == 0) {
        printf("Nenhuma ordem cadastrada.\n");
        return 0;
    }
    imprimir_cabecalho();
    for (i = 0; i < cad->quantidade; i++) {
        imprimir_linha(&cad->itens[i]);
    }
    return cad->quantidade;
}

int ordens_listar_por_situacao(const CadastroOrdens *cad, SituacaoOrdem situacao)
{
    int i, impressas = 0;

    if (cad != NULL) {
        for (i = 0; i < cad->quantidade; i++) {
            if (cad->itens[i].situacao == situacao) {
                if (impressas == 0) {
                    imprimir_cabecalho();
                }
                imprimir_linha(&cad->itens[i]);
                impressas++;
            }
        }
    }
    if (impressas == 0) {
        printf("Nenhuma ordem na situacao %s.\n", ordem_situacao_texto(situacao));
    }
    return impressas;
}

int ordens_listar_por_equipamento(const CadastroOrdens *cad, unsigned int id_equipamento)
{
    int i, impressas = 0;

    if (cad != NULL) {
        for (i = 0; i < cad->quantidade; i++) {
            if (cad->itens[i].id_equipamento == id_equipamento) {
                if (impressas == 0) {
                    imprimir_cabecalho();
                }
                imprimir_linha(&cad->itens[i]);
                impressas++;
            }
        }
    }
    if (impressas == 0) {
        printf("O equipamento %u nao tem ordens.\n", id_equipamento);
    }
    return impressas;
}

int ordens_listar_atrasadas(const CadastroOrdens *cad, Data hoje)
{
    int i, impressas = 0;

    if (cad != NULL) {
        for (i = 0; i < cad->quantidade; i++) {
            const OrdemManutencao *ordem = &cad->itens[i];

            if (!ordem_finalizada(ordem) && !data_vazia(ordem->data_prevista_conclusao) &&
                data_comparar(ordem->data_prevista_conclusao, hoje) < 0) {
                if (impressas == 0) {
                    imprimir_cabecalho();
                }
                imprimir_linha(ordem);
                impressas++;
            }
        }
    }
    if (impressas == 0) {
        printf("Nenhuma ordem atrasada.\n");
    }
    return impressas;
}

int ordens_quantidade(const CadastroOrdens *cad)
{
    if (cad == NULL) {
        return 0;
    }
    return cad->quantidade;
}

void ordem_imprimir(const OrdemManutencao *ordem)
{
    char abertura[11], previsao[11], conclusao[11];

    if (ordem == NULL) {
        return;
    }
    data_para_texto(ordem->data_abertura, abertura);
    data_para_texto(ordem->data_prevista_conclusao, previsao);
    data_para_texto(ordem->data_conclusao, conclusao);

    printf("Codigo ............: %u\n", ordem->codigo);
    printf("Equipamento (id) ..: %u\n", ordem->id_equipamento);
    printf("Abertura ..........: %s\n", abertura);
    printf("Problema ..........: %s\n", ordem->descricao_problema);
    printf("Previsao ..........: %s\n", previsao);
    printf("Conclusao .........: %s\n", conclusao);
    printf("Situacao ..........: %s\n", ordem_situacao_texto(ordem->situacao));
    printf("Observacoes .......: %s\n",
           ordem->observacoes_tecnicas[0] != '\0' ? ordem->observacoes_tecnicas : "-");
}

const char *ordem_situacao_texto(SituacaoOrdem situacao)
{
    switch (situacao) {
        case ORDEM_ABERTA:          return "ABERTA";
        case ORDEM_EM_ANDAMENTO:    return "EM_ANDAMENTO";
        case ORDEM_AGUARDANDO_PECA: return "AGUARDANDO_PECA";
        case ORDEM_CONCLUIDA:       return "CONCLUIDA";
        case ORDEM_CANCELADA:       return "CANCELADA";
    }
    return "?";
}

bool data_valida(Data d)
{
    int dias_no_mes[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool bissexto;

    if (d.ano < 1900 || d.ano > 2100 || d.mes < 1 || d.mes > 12) {
        return false;
    }
    bissexto = (d.ano % 4 == 0 && d.ano % 100 != 0) || d.ano % 400 == 0;
    if (bissexto) {
        dias_no_mes[1] = 29;
    }
    return d.dia >= 1 && d.dia <= dias_no_mes[d.mes - 1];
}

int data_comparar(Data a, Data b)
{
    if (a.ano != b.ano) {
        return a.ano - b.ano;
    }
    if (a.mes != b.mes) {
        return a.mes - b.mes;
    }
    return a.dia - b.dia;
}
