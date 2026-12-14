/*
 * ordem_manutencao.h
 *
 * TAD OrdemManutencao - Sistema de Manutencao de Equipamentos
 * Origem: tabela ordem_manutencao do banco manutencao_equipamentos.
 *
 * Estrutura de dados escolhida: VETOR DINAMICO (alocado com malloc e
 * ampliado com realloc, dobrando a capacidade quando enche), mantido
 * ORDENADO pelo codigo da ordem.
 *
 *  - Os codigos sao gerados pelo proprio TAD em ordem crescente, entao toda
 *    nova ordem entra no FIM do vetor e o vetor continua ordenado.
 *  - Por estar ordenado, a busca por codigo (operacao mais frequente) usa
 *    busca binaria: cerca de log2(n) comparacoes.
 *  - Ordens normalmente nao sao apagadas (sao canceladas); a remocao fica
 *    restrita a ordens abertas por engano e desloca os elementos seguintes.
 */

#ifndef ORDEM_MANUTENCAO_H
#define ORDEM_MANUTENCAO_H

#include <stdbool.h>

/* ------------------------------------------------------------------ */
/* Constantes                                                          */
/* ------------------------------------------------------------------ */

#define TAM_DESCRICAO_PROBLEMA 256   /* 255 caracteres + '\0' (TEXT no banco) */
#define TAM_OBSERVACOES        256   /* 255 caracteres + '\0' (TEXT no banco) */
#define CAPACIDADE_INICIAL_ORDENS 16 /* capacidade usada se 0 for informado   */

/* ------------------------------------------------------------------ */
/* Tipos auxiliares                                                    */
/* ------------------------------------------------------------------ */

/* Data no formato dia/mes/ano. ano == 0 representa "sem data" (NULL no banco). */
typedef struct {
    int dia;
    int mes;
    int ano;
} Data;

/* Valor que representa uma data nao informada (equivale ao NULL do banco). */
#define DATA_VAZIA ((Data){0, 0, 0})

/* Situacoes possiveis de uma ordem (mesmos valores do CHECK ck_ordem_situacao). */
typedef enum {
    ORDEM_ABERTA,
    ORDEM_EM_ANDAMENTO,
    ORDEM_AGUARDANDO_PECA,
    ORDEM_CONCLUIDA,
    ORDEM_CANCELADA
} SituacaoOrdem;

/* Codigos de retorno das operacoes que alteram o cadastro. */
typedef enum {
    ORDEM_OK = 0,                /* operacao realizada com sucesso                 */
    ORDEM_ERRO_PARAMETRO,        /* ponteiro nulo, texto vazio ou id invalido      */
    ORDEM_ERRO_NAO_ENCONTRADA,   /* nao existe ordem com o codigo informado        */
    ORDEM_ERRO_VAZIO,            /* o cadastro nao possui nenhuma ordem            */
    ORDEM_ERRO_MEMORIA,          /* falha ao alocar/realocar memoria               */
    ORDEM_ERRO_DATA,             /* data invalida ou anterior a data de abertura   */
    ORDEM_ERRO_SITUACAO          /* mudanca de situacao nao permitida              */
} ResultadoOrdem;

/* ------------------------------------------------------------------ */
/* Estruturas do TAD                                                   */
/* ------------------------------------------------------------------ */

/* Um registro da tabela ordem_manutencao. A chave e o campo codigo. */
typedef struct {
    unsigned int  codigo;                                  /* chave (PK), gerada pelo TAD    */
    unsigned int  id_equipamento;                          /* FK -> equipamento              */
    Data          data_abertura;                           /* obrigatoria                    */
    char          descricao_problema[TAM_DESCRICAO_PROBLEMA]; /* obrigatoria                 */
    Data          data_prevista_conclusao;                 /* opcional (DATA_VAZIA = NULL)   */
    Data          data_conclusao;                          /* obrigatoria se CONCLUIDA       */
    SituacaoOrdem situacao;                                /* padrao: ORDEM_ABERTA           */
    char          observacoes_tecnicas[TAM_OBSERVACOES];   /* opcional ("" = NULL)           */
} OrdemManutencao;

/* Vetor dinamico que guarda todas as ordens, ordenado por codigo. */
typedef struct {
    OrdemManutencao *itens;          /* vetor alocado dinamicamente             */
    int              quantidade;     /* numero de ordens guardadas              */
    int              capacidade;     /* numero de posicoes alocadas             */
    unsigned int     proximo_codigo; /* proximo codigo a gerar (AUTO_INCREMENT) */
} CadastroOrdens;

/* ------------------------------------------------------------------ */
/* Criacao e destruicao                                                */
/* ------------------------------------------------------------------ */

/*
 * Cria um cadastro de ordens vazio.
 * Parametros: capacidade_inicial - numero de posicoes reservadas no inicio
 *             (se <= 0, usa CAPACIDADE_INICIAL_ORDENS).
 * Retorno: ponteiro para o cadastro criado, ou NULL se faltar memoria.
 */
CadastroOrdens *ordens_criar(int capacidade_inicial);

/*
 * Libera toda a memoria do cadastro (o vetor e a propria estrutura).
 * Parametros: cad - cadastro a destruir (NULL e ignorado).
 * Retorno: nenhum.
 */
void ordens_destruir(CadastroOrdens *cad);

/* ------------------------------------------------------------------ */
/* Insercao e remocao                                                  */
/* ------------------------------------------------------------------ */

/*
 * Abre uma nova ordem (situacao ABERTA) e a insere no FIM do vetor.
 * Se o vetor estiver cheio, dobra a capacidade com realloc antes de inserir.
 * Parametros: cad            - cadastro de ordens;
 *             id_equipamento - equipamento atendido (> 0);
 *             abertura       - data de abertura (obrigatoria e valida);
 *             descricao      - problema relatado (texto nao vazio);
 *             previsao       - previsao de conclusao ou DATA_VAZIA; se
 *                              informada, nao pode ser anterior a abertura;
 *             codigo_gerado  - saida: recebe o codigo da nova ordem (pode ser NULL).
 * Retorno: ORDEM_OK, ORDEM_ERRO_PARAMETRO, ORDEM_ERRO_DATA ou ORDEM_ERRO_MEMORIA.
 */
ResultadoOrdem ordens_abrir(CadastroOrdens *cad, unsigned int id_equipamento,
                            Data abertura, const char *descricao, Data previsao,
                            unsigned int *codigo_gerado);

/*
 * Remove definitivamente uma ordem aberta por engano. So e permitido para
 * ordens na situacao ABERTA; nos demais casos a ordem deve ser cancelada.
 * Desloca uma posicao para tras todas as ordens que estavam depois dela.
 * Parametros: cad - cadastro de ordens; codigo - codigo da ordem.
 * Retorno: ORDEM_OK, ORDEM_ERRO_PARAMETRO, ORDEM_ERRO_VAZIO,
 *          ORDEM_ERRO_NAO_ENCONTRADA ou ORDEM_ERRO_SITUACAO.
 */
ResultadoOrdem ordens_remover(CadastroOrdens *cad, unsigned int codigo);

/* ------------------------------------------------------------------ */
/* Busca                                                               */
/* ------------------------------------------------------------------ */

/*
 * Procura uma ordem pelo codigo usando busca binaria.
 * Parametros: cad - cadastro de ordens; codigo - codigo procurado.
 * Retorno: ponteiro (somente leitura) para a ordem, ou NULL se o cadastro
 *          for NULL, estiver vazio ou o codigo nao existir.
 */
const OrdemManutencao *ordens_buscar(const CadastroOrdens *cad, unsigned int codigo);

/* ------------------------------------------------------------------ */
/* Atualizacao                                                         */
/* ------------------------------------------------------------------ */

/*
 * Muda a situacao de uma ordem para ABERTA, EM_ANDAMENTO, AGUARDANDO_PECA
 * ou CANCELADA. Para concluir use ordens_concluir. Ordens CONCLUIDA ou
 * CANCELADA nao podem mais mudar de situacao.
 * Parametros: cad - cadastro; codigo - ordem a alterar; nova - nova situacao.
 * Retorno: ORDEM_OK, ORDEM_ERRO_PARAMETRO, ORDEM_ERRO_VAZIO,
 *          ORDEM_ERRO_NAO_ENCONTRADA ou ORDEM_ERRO_SITUACAO.
 */
ResultadoOrdem ordens_atualizar_situacao(CadastroOrdens *cad, unsigned int codigo,
                                         SituacaoOrdem nova);

/*
 * Conclui uma ordem: grava a data de conclusao, as observacoes finais e muda
 * a situacao para CONCLUIDA. A data nao pode ser anterior a abertura.
 * Parametros: cad - cadastro; codigo - ordem a concluir;
 *             conclusao - data de conclusao (obrigatoria e valida);
 *             observacoes - texto final dos tecnicos (NULL mantem o atual).
 * Retorno: ORDEM_OK, ORDEM_ERRO_PARAMETRO, ORDEM_ERRO_VAZIO,
 *          ORDEM_ERRO_NAO_ENCONTRADA, ORDEM_ERRO_DATA ou ORDEM_ERRO_SITUACAO.
 */
ResultadoOrdem ordens_concluir(CadastroOrdens *cad, unsigned int codigo,
                               Data conclusao, const char *observacoes);

/*
 * Substitui as observacoes tecnicas de uma ordem ainda nao finalizada.
 * Parametros: cad - cadastro; codigo - ordem; texto - novas observacoes
 *             (string vazia apaga as observacoes).
 * Retorno: ORDEM_OK, ORDEM_ERRO_PARAMETRO, ORDEM_ERRO_VAZIO,
 *          ORDEM_ERRO_NAO_ENCONTRADA ou ORDEM_ERRO_SITUACAO.
 */
ResultadoOrdem ordens_atualizar_observacoes(CadastroOrdens *cad, unsigned int codigo,
                                            const char *texto);

/*
 * Altera a data prevista de conclusao de uma ordem ainda nao finalizada.
 * Parametros: cad - cadastro; codigo - ordem; nova_previsao - nova data ou
 *             DATA_VAZIA; nao pode ser anterior a data de abertura.
 * Retorno: ORDEM_OK, ORDEM_ERRO_PARAMETRO, ORDEM_ERRO_VAZIO,
 *          ORDEM_ERRO_NAO_ENCONTRADA, ORDEM_ERRO_DATA ou ORDEM_ERRO_SITUACAO.
 */
ResultadoOrdem ordens_alterar_previsao(CadastroOrdens *cad, unsigned int codigo,
                                       Data nova_previsao);

/* ------------------------------------------------------------------ */
/* Listagens (percorrem o vetor do inicio ao fim)                      */
/* ------------------------------------------------------------------ */

/*
 * Imprime todas as ordens, em ordem crescente de codigo.
 * Parametros: cad - cadastro de ordens.
 * Retorno: quantidade de ordens impressas (0 se vazio ou cad == NULL).
 */
int ordens_listar_todas(const CadastroOrdens *cad);

/*
 * Imprime as ordens que estao na situacao informada (ex.: todas as ABERTA).
 * Parametros: cad - cadastro de ordens; situacao - situacao a filtrar.
 * Retorno: quantidade de ordens impressas.
 */
int ordens_listar_por_situacao(const CadastroOrdens *cad, SituacaoOrdem situacao);

/*
 * Imprime o historico de ordens de um equipamento.
 * Parametros: cad - cadastro de ordens; id_equipamento - equipamento.
 * Retorno: quantidade de ordens impressas.
 */
int ordens_listar_por_equipamento(const CadastroOrdens *cad, unsigned int id_equipamento);

/*
 * Imprime as ordens nao finalizadas cuja previsao de conclusao ja passou.
 * Parametros: cad - cadastro de ordens; hoje - data de referencia.
 * Retorno: quantidade de ordens atrasadas impressas.
 */
int ordens_listar_atrasadas(const CadastroOrdens *cad, Data hoje);

/* ------------------------------------------------------------------ */
/* Funcoes auxiliares                                                  */
/* ------------------------------------------------------------------ */

/*
 * Informa quantas ordens estao guardadas.
 * Parametros: cad - cadastro de ordens.
 * Retorno: numero de ordens (0 se cad == NULL).
 */
int ordens_quantidade(const CadastroOrdens *cad);

/*
 * Imprime os dados de uma ordem em formato legivel.
 * Parametros: ordem - ordem a imprimir (NULL e ignorado).
 * Retorno: nenhum.
 */
void ordem_imprimir(const OrdemManutencao *ordem);

/*
 * Converte uma situacao para texto (ex.: ORDEM_AGUARDANDO_PECA -> "AGUARDANDO_PECA").
 * Parametros: situacao - valor do enum.
 * Retorno: texto constante com o nome da situacao.
 */
const char *ordem_situacao_texto(SituacaoOrdem situacao);

/*
 * Verifica se uma data existe no calendario (considera anos bissextos).
 * Parametros: d - data a verificar.
 * Retorno: true se a data e valida; false caso contrario (inclusive DATA_VAZIA).
 */
bool data_valida(Data d);

/*
 * Compara duas datas.
 * Parametros: a, b - datas a comparar.
 * Retorno: valor negativo se a < b, 0 se iguais, positivo se a > b.
 */
int data_comparar(Data a, Data b);

#endif /* ORDEM_MANUTENCAO_H */
