/*
 * Compilacao (Windows ou Linux), tudo em UMA linha:
 *   gcc -std=c99 -Wall -Wextra *.c -o manutencao_tad
 *
 * Execucao:
 *   Windows: .\manutencao_tad.exe      Linux: ./manutencao_tad
 */

#include <stdio.h>
#include <string.h>
#include "ordem_manutencao.h"
#include "tecnico.h"
#include "entrada.h"

#define MAIOR_CODIGO 999999
#define CAPACIDADE_INICIAL 4

static void mostrar_resultado_ordem(ResultadoOrdem resultado, const char *sucesso)
{
    switch (resultado) {
        case ORDEM_OK:                  printf("%s\n", sucesso); break;
        case ORDEM_ERRO_PARAMETRO:      printf("Dado invalido.\n"); break;
        case ORDEM_ERRO_NAO_ENCONTRADA: printf("Ordem nao encontrada.\n"); break;
        case ORDEM_ERRO_VAZIO:          printf("Nenhuma ordem cadastrada.\n"); break;
        case ORDEM_ERRO_MEMORIA:        printf("Falta de memoria.\n"); break;
        case ORDEM_ERRO_DATA:
            printf("Data invalida ou anterior a data de abertura.\n");
            break;
        case ORDEM_ERRO_SITUACAO:
            printf("Operacao nao permitida na situacao atual da ordem.\n");
            break;
    }
}

static void mostrar_resultado_tecnico(ResultadoTecnico resultado, const char *sucesso)
{
    switch (resultado) {
        case TECNICO_OK:                  printf("%s\n", sucesso); break;
        case TECNICO_ERRO_PARAMETRO:
            printf("Dado invalido (o CPF deve ter 11 digitos, sem pontos).\n");
            break;
        case TECNICO_ERRO_NAO_ENCONTRADO: printf("Tecnico nao encontrado.\n"); break;
        case TECNICO_ERRO_VAZIO:          printf("Nenhum tecnico cadastrado.\n"); break;
        case TECNICO_ERRO_CHEIO:
            printf("Cadastro cheio: limite de %d tecnicos.\n", MAX_TECNICOS);
            break;
        case TECNICO_ERRO_CPF_DUPLICADO:  printf("Ja existe tecnico com esse CPF.\n"); break;
        case TECNICO_ERRO_ESPECIALIDADE:
            printf("Especialidade repetida, inexistente, limite de %d atingido\n"
                   "ou tentativa de remover a unica especialidade.\n", MAX_ESPECIALIDADES);
            break;
    }
}

static unsigned int ler_codigo_ordem(void)
{
    return (unsigned int) ler_inteiro("Codigo da ordem: ", 1, MAIOR_CODIGO);
}

static unsigned int ler_id_tecnico(void)
{
    return (unsigned int) ler_inteiro("Id do tecnico: ", 1, MAIOR_CODIGO);
}

static SituacaoOrdem ler_situacao_qualquer(void)
{
    int i;

    for (i = ORDEM_ABERTA; i <= ORDEM_CANCELADA; i++) {
        printf("  %d - %s\n", i + 1, ordem_situacao_texto((SituacaoOrdem) i));
    }
    return (SituacaoOrdem) (ler_inteiro("Situacao: ", 1, 5) - 1);
}

static void carregar_exemplos(CadastroOrdens *ordens, CadastroTecnicos *tecnicos)
{
    unsigned int id;

    if (ordens_quantidade(ordens) > 0 || tecnicos_quantidade(tecnicos) > 0) {
        printf("Os exemplos so podem ser carregados com os cadastros vazios.\n");
        return;
    }

    tecnicos_inserir(tecnicos, "Joao Pedro Alves", "12312312300", "38998001001",
                     "joao.alves@manutencao.com", "Computadores", &id);
    tecnicos_adicionar_especialidade(tecnicos, id, "Redes");
    tecnicos_inserir(tecnicos, "Mariana Ferreira Costa", "45645645600", "38998001002",
                     "mariana.costa@manutencao.com", "Impressoras", &id);
    tecnicos_adicionar_especialidade(tecnicos, id, "Computadores");
    tecnicos_inserir(tecnicos, "Rafael Gomes Pereira", "78978978900", "38998001003",
                     "rafael.pereira@manutencao.com", "Eletromecanica", &id);
    tecnicos_adicionar_especialidade(tecnicos, id, "Equipamentos industriais");
    tecnicos_inserir(tecnicos, "Luciana Ribeiro Dias", "32132132100", "38998001004",
                     "luciana.dias@manutencao.com", "Software", &id);
    tecnicos_adicionar_especialidade(tecnicos, id, "Computadores");

    ordens_abrir(ordens, 3, (Data){1, 12, 2026}, "Motor da serra nao liga",
                 (Data){5, 12, 2026}, &id);
    ordens_atualizar_situacao(ordens, id, ORDEM_AGUARDANDO_PECA);
    ordens_atualizar_observacoes(ordens, id, "Aguardando motor novo do fornecedor");

    ordens_abrir(ordens, 1, (Data){11, 12, 2026}, "Notebook superaquecendo e desligando",
                 (Data){18, 12, 2026}, &id);
    ordens_atualizar_situacao(ordens, id, ORDEM_EM_ANDAMENTO);

    ordens_abrir(ordens, 2, (Data){20, 11, 2026}, "Papel atolando na bandeja 2",
                 (Data){25, 11, 2026}, &id);
    ordens_concluir(ordens, id, (Data){24, 11, 2026}, "Rolete de tracao trocado");

    ordens_abrir(ordens, 5, (Data){2, 12, 2026}, "Windows nao inicia",
                 (Data){4, 12, 2026}, &id);
    ordens_concluir(ordens, id, (Data){3, 12, 2026}, "Sistema reinstalado");

    ordens_abrir(ordens, 3, (Data){10, 10, 2026}, "Lamina desalinhada",
                 (Data){15, 10, 2026}, &id);
    ordens_concluir(ordens, id, (Data){14, 10, 2026}, "Lamina alinhada e lubrificada");

    ordens_abrir(ordens, 6, (Data){12, 12, 2026}, "Impressoes saindo apagadas",
                 (Data){16, 12, 2026}, &id);
    ordens_atualizar_situacao(ordens, id, ORDEM_CANCELADA);

    printf("Exemplos carregados: %d tecnicos e %d ordens.\n",
           tecnicos_quantidade(tecnicos), ordens_quantidade(ordens));
    printf("O vetor de ordens comecou com capacidade %d e agora tem capacidade %d.\n",
           CAPACIDADE_INICIAL, ordens->capacidade);
}

static void ordens_abrir_nova(CadastroOrdens *ordens)
{
    unsigned int id_equipamento, codigo;
    char descricao[TAM_DESCRICAO_PROBLEMA];
    Data abertura, previsao;
    ResultadoOrdem resultado;

    id_equipamento = (unsigned int) ler_inteiro("Id do equipamento: ", 1, MAIOR_CODIGO);
    abertura = ler_data("Data de abertura (dd/mm/aaaa, Enter = hoje): ");
    if (abertura.ano == 0) {
        abertura = data_de_hoje();
    }
    ler_texto_obrigatorio("Descricao do problema: ", descricao, sizeof(descricao));
    previsao = ler_data("Previsao de conclusao (Enter = sem previsao): ");

    resultado = ordens_abrir(ordens, id_equipamento, abertura, descricao, previsao, &codigo);
    if (resultado == ORDEM_OK) {
        printf("Ordem aberta com o codigo %u. (%d ordens, capacidade %d)\n",
               codigo, ordens->quantidade, ordens->capacidade);
    } else {
        mostrar_resultado_ordem(resultado, "");
    }
}

static void ordens_mudar_situacao(CadastroOrdens *ordens)
{
    const SituacaoOrdem opcoes[] = {
        ORDEM_ABERTA, ORDEM_EM_ANDAMENTO, ORDEM_AGUARDANDO_PECA, ORDEM_CANCELADA
    };
    unsigned int codigo = ler_codigo_ordem();
    int i, escolha;

    for (i = 0; i < 4; i++) {
        printf("  %d - %s\n", i + 1, ordem_situacao_texto(opcoes[i]));
    }
    printf("  (para concluir use a opcao Concluir ordem)\n");
    escolha = ler_inteiro("Nova situacao: ", 1, 4);
    mostrar_resultado_ordem(ordens_atualizar_situacao(ordens, codigo, opcoes[escolha - 1]),
                            "Situacao alterada.");
}

static void ordens_concluir_ordem(CadastroOrdens *ordens)
{
    unsigned int codigo = ler_codigo_ordem();
    char observacoes[TAM_OBSERVACOES];
    Data conclusao;

    conclusao = ler_data("Data de conclusao (Enter = hoje): ");
    if (conclusao.ano == 0) {
        conclusao = data_de_hoje();
    }
    ler_texto("Observacoes finais (Enter mantem as atuais): ", observacoes, sizeof(observacoes));
    mostrar_resultado_ordem(ordens_concluir(ordens, codigo, conclusao,
                                            observacoes[0] != '\0' ? observacoes : NULL),
                            "Ordem concluida.");
}

static void menu_ordens(CadastroOrdens *ordens)
{
    int opcao;
    unsigned int codigo;
    char texto[TAM_OBSERVACOES];
    const OrdemManutencao *ordem;

    do {
        printf("\n===== ORDENS DE MANUTENCAO (%d ordens, capacidade do vetor %d) =====\n",
               ordens->quantidade, ordens->capacidade);
        printf(" 1 - Abrir ordem\n");
        printf(" 2 - Buscar ordem por codigo\n");
        printf(" 3 - Listar todas\n");
        printf(" 4 - Listar por situacao\n");
        printf(" 5 - Listar por equipamento\n");
        printf(" 6 - Listar atrasadas\n");
        printf(" 7 - Mudar situacao\n");
        printf(" 8 - Concluir ordem\n");
        printf(" 9 - Alterar previsao de conclusao\n");
        printf("10 - Atualizar observacoes tecnicas\n");
        printf("11 - Remover ordem aberta por engano\n");
        printf(" 0 - Voltar\n");
        opcao = ler_inteiro("Opcao: ", 0, 11);
        printf("\n");

        switch (opcao) {
            case 1:
                ordens_abrir_nova(ordens);
                break;
            case 2:
                ordem = ordens_buscar(ordens, ler_codigo_ordem());
                if (ordem != NULL) {
                    ordem_imprimir(ordem);
                } else {
                    printf("Ordem nao encontrada.\n");
                }
                break;
            case 3:
                ordens_listar_todas(ordens);
                break;
            case 4:
                ordens_listar_por_situacao(ordens, ler_situacao_qualquer());
                break;
            case 5:
                ordens_listar_por_equipamento(ordens,
                    (unsigned int) ler_inteiro("Id do equipamento: ", 1, MAIOR_CODIGO));
                break;
            case 6:
                ordens_listar_atrasadas(ordens, data_de_hoje());
                break;
            case 7:
                ordens_mudar_situacao(ordens);
                break;
            case 8:
                ordens_concluir_ordem(ordens);
                break;
            case 9:
                codigo = ler_codigo_ordem();
                mostrar_resultado_ordem(
                    ordens_alterar_previsao(ordens, codigo,
                        ler_data("Nova previsao (Enter = sem previsao): ")),
                    "Previsao alterada.");
                break;
            case 10:
                codigo = ler_codigo_ordem();
                ler_texto("Novas observacoes (Enter apaga): ", texto, sizeof(texto));
                mostrar_resultado_ordem(ordens_atualizar_observacoes(ordens, codigo, texto),
                                        "Observacoes atualizadas.");
                break;
            case 11:
                codigo = ler_codigo_ordem();
                ler_texto("Confirma a remocao? (s/n): ", texto, sizeof(texto));
                if (texto[0] == 's' || texto[0] == 'S') {
                    mostrar_resultado_ordem(ordens_remover(ordens, codigo), "Ordem removida.");
                }
                break;
        }
        if (opcao != 0) {
            pausar();
        }
    } while (opcao != 0);
}

static void tecnicos_cadastrar(CadastroTecnicos *tecnicos)
{
    char nome[TAM_NOME_TECNICO], cpf[32], telefone[TAM_TELEFONE];
    char email[TAM_EMAIL], especialidade[TAM_ESPECIALIDADE];
    unsigned int id;
    ResultadoTecnico resultado;

    if (tecnicos_cheio(tecnicos)) {
        mostrar_resultado_tecnico(TECNICO_ERRO_CHEIO, "");
        return;
    }
    ler_texto_obrigatorio("Nome completo: ", nome, sizeof(nome));
    ler_texto_obrigatorio("CPF (11 digitos, sem pontos): ", cpf, sizeof(cpf));
    ler_texto_obrigatorio("Telefone: ", telefone, sizeof(telefone));
    ler_texto_obrigatorio("E-mail: ", email, sizeof(email));
    ler_texto_obrigatorio("Primeira especialidade: ", especialidade, sizeof(especialidade));

    resultado = tecnicos_inserir(tecnicos, nome, cpf, telefone, email, especialidade, &id);
    if (resultado == TECNICO_OK) {
        printf("Tecnico cadastrado com o id %u.\n", id);
    } else {
        mostrar_resultado_tecnico(resultado, "");
    }
}

static void tecnicos_atualizar(CadastroTecnicos *tecnicos)
{
    unsigned int id = ler_id_tecnico();
    char telefone[TAM_TELEFONE], email[TAM_EMAIL];

    ler_texto("Novo telefone (Enter mantem): ", telefone, sizeof(telefone));
    ler_texto("Novo e-mail (Enter mantem): ", email, sizeof(email));
    mostrar_resultado_tecnico(
        tecnicos_atualizar_contato(tecnicos, id,
                                   telefone[0] != '\0' ? telefone : NULL,
                                   email[0] != '\0' ? email : NULL),
        "Contato atualizado.");
}

static void menu_tecnicos(CadastroTecnicos *tecnicos)
{
    int opcao;
    unsigned int id;
    char texto[TAM_ESPECIALIDADE];
    char cpf[32];
    const Tecnico *tecnico;

    do {
        printf("\n===== TECNICOS (%d de %d) =====\n", tecnicos->quantidade, MAX_TECNICOS);
        printf(" 1 - Cadastrar tecnico\n");
        printf(" 2 - Buscar por id\n");
        printf(" 3 - Buscar por CPF\n");
        printf(" 4 - Listar todos\n");
        printf(" 5 - Listar ativos\n");
        printf(" 6 - Listar por especialidade\n");
        printf(" 7 - Atualizar telefone e e-mail\n");
        printf(" 8 - Ativar ou desativar tecnico\n");
        printf(" 9 - Adicionar especialidade\n");
        printf("10 - Remover especialidade\n");
        printf("11 - Remover tecnico cadastrado por engano\n");
        printf(" 0 - Voltar\n");
        opcao = ler_inteiro("Opcao: ", 0, 11);
        printf("\n");

        switch (opcao) {
            case 1:
                tecnicos_cadastrar(tecnicos);
                break;
            case 2:
                tecnico = tecnicos_buscar_por_id(tecnicos, ler_id_tecnico());
                if (tecnico != NULL) {
                    tecnico_imprimir(tecnico);
                } else {
                    printf("Tecnico nao encontrado.\n");
                }
                break;
            case 3:
                ler_texto_obrigatorio("CPF: ", cpf, sizeof(cpf));
                tecnico = tecnicos_buscar_por_cpf(tecnicos, cpf);
                if (tecnico != NULL) {
                    tecnico_imprimir(tecnico);
                } else {
                    printf("Tecnico nao encontrado.\n");
                }
                break;
            case 4:
                tecnicos_listar_todos(tecnicos);
                break;
            case 5:
                tecnicos_listar_ativos(tecnicos);
                break;
            case 6:
                ler_texto_obrigatorio("Especialidade: ", texto, sizeof(texto));
                tecnicos_listar_por_especialidade(tecnicos, texto);
                break;
            case 7:
                tecnicos_atualizar(tecnicos);
                break;
            case 8:
                id = ler_id_tecnico();
                mostrar_resultado_tecnico(
                    tecnicos_definir_ativo(tecnicos, id,
                        ler_inteiro("1 - Ativar   2 - Desativar: ", 1, 2) == 1),
                    "Situacao do tecnico alterada.");
                break;
            case 9:
                id = ler_id_tecnico();
                ler_texto_obrigatorio("Especialidade: ", texto, sizeof(texto));
                mostrar_resultado_tecnico(tecnicos_adicionar_especialidade(tecnicos, id, texto),
                                          "Especialidade adicionada.");
                break;
            case 10:
                id = ler_id_tecnico();
                ler_texto_obrigatorio("Especialidade: ", texto, sizeof(texto));
                mostrar_resultado_tecnico(tecnicos_remover_especialidade(tecnicos, id, texto),
                                          "Especialidade removida.");
                break;
            case 11:
                id = ler_id_tecnico();
                ler_texto("Confirma a remocao? (s/n): ", texto, sizeof(texto));
                if (texto[0] == 's' || texto[0] == 'S') {
                    mostrar_resultado_tecnico(tecnicos_remover(tecnicos, id), "Tecnico removido.");
                }
                break;
        }
        if (opcao != 0) {
            pausar();
        }
    } while (opcao != 0);
}

int main(void)
{
    CadastroOrdens *ordens;
    CadastroTecnicos tecnicos;
    int opcao;

    ordens = ordens_criar(CAPACIDADE_INICIAL);
    if (ordens == NULL) {
        printf("Falta de memoria para criar o cadastro de ordens.\n");
        return 1;
    }
    tecnicos_inicializar(&tecnicos);

    do {
        printf("\n===== SISTEMA DE MANUTENCAO DE EQUIPAMENTOS =====\n");
        printf("1 - Ordens de manutencao (vetor dinamico)\n");
        printf("2 - Tecnicos (vetor estatico)\n");
        printf("3 - Carregar dados de exemplo\n");
        printf("0 - Sair\n");
        opcao = ler_inteiro("Opcao: ", 0, 3);

        switch (opcao) {
            case 1:
                menu_ordens(ordens);
                break;
            case 2:
                menu_tecnicos(&tecnicos);
                break;
            case 3:
                carregar_exemplos(ordens, &tecnicos);
                pausar();
                break;
        }
    } while (opcao != 0);

    ordens_destruir(ordens);
    printf("Memoria liberada. Ate logo!\n");
    return 0;
}
