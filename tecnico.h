/*
 * tecnico.h
 *
 * TAD Tecnico - Sistema de Manutencao de Equipamentos
 * Origem: tabelas tecnico e tecnico_especialidade do banco
 * manutencao_equipamentos.
 *
 * Estrutura de dados escolhida: VETOR ESTATICO (tamanho fixo MAX_TECNICOS,
 * definido em tempo de compilacao), mantido ORDENADO pelo id do tecnico.
 *
 *  - A equipe de tecnicos e pequena e cresce pouco, entao o limite maximo e
 *    conhecido e nao ha necessidade de malloc/realloc/free.
 *  - Os ids sao gerados pelo TAD em ordem crescente: todo novo tecnico entra
 *    no FIM do vetor e o vetor continua ordenado, permitindo busca binaria.
 *  - As especialidades (atributo multivalorado 1..n) ficam dentro do proprio
 *    tecnico, em uma matriz de tamanho fixo.
 */

#ifndef TECNICO_H
#define TECNICO_H

#include <stdbool.h>

/* ------------------------------------------------------------------ */
/* Constantes                                                          */
/* ------------------------------------------------------------------ */

#define MAX_TECNICOS        50   /* tamanho maximo da equipe               */
#define MAX_ESPECIALIDADES   5   /* especialidades por tecnico             */
#define TAM_NOME_TECNICO   121   /* VARCHAR(120) + '\0'                    */
#define TAM_CPF             12   /* CHAR(11) + '\0' (somente digitos)      */
#define TAM_TELEFONE        21   /* VARCHAR(20) + '\0'                     */
#define TAM_EMAIL          121   /* VARCHAR(120) + '\0'                    */
#define TAM_ESPECIALIDADE   61   /* VARCHAR(60) + '\0'                     */

/* ------------------------------------------------------------------ */
/* Tipos auxiliares                                                    */
/* ------------------------------------------------------------------ */

/* Codigos de retorno das operacoes que alteram o cadastro. */
typedef enum {
    TECNICO_OK = 0,                 /* operacao realizada com sucesso              */
    TECNICO_ERRO_PARAMETRO,         /* ponteiro nulo, texto vazio ou CPF invalido  */
    TECNICO_ERRO_NAO_ENCONTRADO,    /* nao existe tecnico com o id/CPF informado   */
    TECNICO_ERRO_VAZIO,             /* o cadastro nao possui nenhum tecnico        */
    TECNICO_ERRO_CHEIO,             /* o vetor ja tem MAX_TECNICOS tecnicos        */
    TECNICO_ERRO_CPF_DUPLICADO,     /* ja existe tecnico com esse CPF (UNIQUE)     */
    TECNICO_ERRO_ESPECIALIDADE      /* especialidade repetida, limite atingido ou
                                       tentativa de remover a unica especialidade */
} ResultadoTecnico;

/* ------------------------------------------------------------------ */
/* Estruturas do TAD                                                   */
/* ------------------------------------------------------------------ */

/* Um tecnico (tabela tecnico + suas linhas em tecnico_especialidade).
   A chave e o campo id_tecnico. */
typedef struct {
    unsigned int id_tecnico;                                       /* chave (PK), gerada pelo TAD */
    char nome_completo[TAM_NOME_TECNICO];
    char cpf[TAM_CPF];                                             /* unico (UNIQUE)              */
    char telefone[TAM_TELEFONE];
    char email[TAM_EMAIL];
    bool ativo;                                                    /* padrao: true                */
    char especialidades[MAX_ESPECIALIDADES][TAM_ESPECIALIDADE];    /* de 1 a 5 especialidades     */
    int  qtd_especialidades;                                       /* quantas estao preenchidas   */
} Tecnico;

/* Vetor estatico que guarda a equipe, ordenado por id_tecnico. */
typedef struct {
    Tecnico      itens[MAX_TECNICOS]; /* posicoes reservadas em tempo de compilacao */
    int          quantidade;          /* numero de tecnicos guardados               */
    unsigned int proximo_id;          /* proximo id a gerar (AUTO_INCREMENT)        */
} CadastroTecnicos;

/* ------------------------------------------------------------------ */
/* Criacao                                                             */
/* ------------------------------------------------------------------ */

/*
 * Prepara um cadastro vazio (quantidade = 0, proximo_id = 1).
 * Nao aloca memoria: o vetor ja existe dentro da estrutura.
 * Parametros: cad - cadastro a inicializar (NULL e ignorado).
 * Retorno: nenhum.
 */
void tecnicos_inicializar(CadastroTecnicos *cad);

/* ------------------------------------------------------------------ */
/* Insercao e remocao                                                  */
/* ------------------------------------------------------------------ */

/*
 * Cadastra um tecnico ativo no FIM do vetor, com uma primeira especialidade
 * (o modelo exige pelo menos uma). Recusa se o vetor estiver cheio ou se o
 * CPF ja estiver cadastrado.
 * Parametros: cad - cadastro; nome, cpf (11 digitos), telefone, email -
 *             dados do tecnico (textos nao vazios); especialidade - primeira
 *             especialidade; id_gerado - saida: recebe o id criado (pode ser NULL).
 * Retorno: TECNICO_OK, TECNICO_ERRO_PARAMETRO, TECNICO_ERRO_CHEIO ou
 *          TECNICO_ERRO_CPF_DUPLICADO.
 */
ResultadoTecnico tecnicos_inserir(CadastroTecnicos *cad, const char *nome,
                                  const char *cpf, const char *telefone,
                                  const char *email, const char *especialidade,
                                  unsigned int *id_gerado);

/*
 * Remove definitivamente um tecnico cadastrado por engano, deslocando uma
 * posicao para tras os tecnicos seguintes (o vetor continua ordenado).
 * Tecnico que saiu da empresa deve ser desativado, nao removido.
 * Parametros: cad - cadastro; id - id do tecnico.
 * Retorno: TECNICO_OK, TECNICO_ERRO_PARAMETRO, TECNICO_ERRO_VAZIO ou
 *          TECNICO_ERRO_NAO_ENCONTRADO.
 */
ResultadoTecnico tecnicos_remover(CadastroTecnicos *cad, unsigned int id);

/* ------------------------------------------------------------------ */
/* Busca                                                               */
/* ------------------------------------------------------------------ */

/*
 * Procura um tecnico pelo id usando busca binaria.
 * Parametros: cad - cadastro; id - id procurado.
 * Retorno: ponteiro (somente leitura) para o tecnico, ou NULL se o cadastro
 *          for NULL, estiver vazio ou o id nao existir.
 */
const Tecnico *tecnicos_buscar_por_id(const CadastroTecnicos *cad, unsigned int id);

/*
 * Procura um tecnico pelo CPF (busca sequencial, pois o vetor esta
 * ordenado por id e nao por CPF).
 * Parametros: cad - cadastro; cpf - CPF com 11 digitos.
 * Retorno: ponteiro (somente leitura) para o tecnico, ou NULL se nao achar.
 */
const Tecnico *tecnicos_buscar_por_cpf(const CadastroTecnicos *cad, const char *cpf);

/* ------------------------------------------------------------------ */
/* Atualizacao                                                         */
/* ------------------------------------------------------------------ */

/*
 * Atualiza telefone e e-mail de um tecnico.
 * Parametros: cad - cadastro; id - tecnico; telefone, email - novos valores
 *             (NULL mantem o valor atual).
 * Retorno: TECNICO_OK, TECNICO_ERRO_PARAMETRO, TECNICO_ERRO_VAZIO ou
 *          TECNICO_ERRO_NAO_ENCONTRADO.
 */
ResultadoTecnico tecnicos_atualizar_contato(CadastroTecnicos *cad, unsigned int id,
                                            const char *telefone, const char *email);

/*
 * Ativa ou desativa um tecnico (desativar substitui a remocao, preservando o
 * historico de participacoes em ordens).
 * Parametros: cad - cadastro; id - tecnico; ativo - true ativa, false desativa.
 * Retorno: TECNICO_OK, TECNICO_ERRO_PARAMETRO, TECNICO_ERRO_VAZIO ou
 *          TECNICO_ERRO_NAO_ENCONTRADO.
 */
ResultadoTecnico tecnicos_definir_ativo(CadastroTecnicos *cad, unsigned int id, bool ativo);

/*
 * Acrescenta uma especialidade ao tecnico (no fim da sua lista).
 * Parametros: cad - cadastro; id - tecnico; especialidade - texto nao vazio.
 * Retorno: TECNICO_OK, TECNICO_ERRO_PARAMETRO, TECNICO_ERRO_VAZIO,
 *          TECNICO_ERRO_NAO_ENCONTRADO ou TECNICO_ERRO_ESPECIALIDADE
 *          (repetida ou ja possui MAX_ESPECIALIDADES).
 */
ResultadoTecnico tecnicos_adicionar_especialidade(CadastroTecnicos *cad, unsigned int id,
                                                  const char *especialidade);

/*
 * Retira uma especialidade do tecnico. Recusa retirar a unica especialidade,
 * pois o modelo exige pelo menos uma (cardinalidade 1,n).
 * Parametros: cad - cadastro; id - tecnico; especialidade - texto a retirar.
 * Retorno: TECNICO_OK, TECNICO_ERRO_PARAMETRO, TECNICO_ERRO_VAZIO,
 *          TECNICO_ERRO_NAO_ENCONTRADO ou TECNICO_ERRO_ESPECIALIDADE.
 */
ResultadoTecnico tecnicos_remover_especialidade(CadastroTecnicos *cad, unsigned int id,
                                                const char *especialidade);

/* ------------------------------------------------------------------ */
/* Listagens (percorrem o vetor do inicio ao fim)                      */
/* ------------------------------------------------------------------ */

/*
 * Imprime todos os tecnicos, ativos e inativos, em ordem de id.
 * Parametros: cad - cadastro.
 * Retorno: quantidade de tecnicos impressos (0 se vazio ou cad == NULL).
 */
int tecnicos_listar_todos(const CadastroTecnicos *cad);

/*
 * Imprime somente os tecnicos ativos (disponiveis para receber ordens).
 * Parametros: cad - cadastro.
 * Retorno: quantidade de tecnicos impressos.
 */
int tecnicos_listar_ativos(const CadastroTecnicos *cad);

/*
 * Imprime os tecnicos ativos que possuem a especialidade informada.
 * Parametros: cad - cadastro; especialidade - texto procurado.
 * Retorno: quantidade de tecnicos impressos.
 */
int tecnicos_listar_por_especialidade(const CadastroTecnicos *cad,
                                      const char *especialidade);

/* ------------------------------------------------------------------ */
/* Funcoes auxiliares                                                  */
/* ------------------------------------------------------------------ */

/*
 * Informa quantos tecnicos estao cadastrados.
 * Parametros: cad - cadastro.
 * Retorno: numero de tecnicos (0 se cad == NULL).
 */
int tecnicos_quantidade(const CadastroTecnicos *cad);

/*
 * Informa se o vetor atingiu MAX_TECNICOS.
 * Parametros: cad - cadastro.
 * Retorno: true se nao cabe mais nenhum tecnico (ou cad == NULL).
 */
bool tecnicos_cheio(const CadastroTecnicos *cad);

/*
 * Imprime os dados de um tecnico em formato legivel.
 * Parametros: tecnico - tecnico a imprimir (NULL e ignorado).
 * Retorno: nenhum.
 */
void tecnico_imprimir(const Tecnico *tecnico);

#endif /* TECNICO_H */
