#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "tecnico.h"

static bool texto_vazio(const char *texto)
{
    return texto == NULL || texto[0] == '\0';
}

static void copiar_texto(char *destino, const char *origem, int tamanho)
{
    strncpy(destino, origem, tamanho - 1);
    destino[tamanho - 1] = '\0';
}

static bool cpf_valido(const char *cpf)
{
    int i;

    if (cpf == NULL || strlen(cpf) != 11) {
        return false;
    }
    for (i = 0; i < 11; i++) {
        if (!isdigit((unsigned char) cpf[i])) {
            return false;
        }
    }
    return true;
}

static bool textos_iguais(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char) *a) != tolower((unsigned char) *b)) {
            return false;
        }
        a++;
        b++;
    }
    return *a == *b;
}

static int posicao_do_tecnico(const CadastroTecnicos *cad, unsigned int id)
{
    int inicio = 0;
    int fim = cad->quantidade - 1;

    while (inicio <= fim) {
        int meio = (inicio + fim) / 2;

        if (cad->itens[meio].id_tecnico == id) {
            return meio;
        }
        if (cad->itens[meio].id_tecnico < id) {
            inicio = meio + 1;
        } else {
            fim = meio - 1;
        }
    }
    return -1;
}

static int posicao_da_especialidade(const Tecnico *tecnico, const char *especialidade)
{
    int i;

    for (i = 0; i < tecnico->qtd_especialidades; i++) {
        if (textos_iguais(tecnico->especialidades[i], especialidade)) {
            return i;
        }
    }
    return -1;
}

static ResultadoTecnico localizar(CadastroTecnicos *cad, unsigned int id, Tecnico **tecnico)
{
    int pos;

    if (cad == NULL) {
        return TECNICO_ERRO_PARAMETRO;
    }
    if (cad->quantidade == 0) {
        return TECNICO_ERRO_VAZIO;
    }
    pos = posicao_do_tecnico(cad, id);
    if (pos == -1) {
        return TECNICO_ERRO_NAO_ENCONTRADO;
    }
    *tecnico = &cad->itens[pos];
    return TECNICO_OK;
}

static void imprimir_linha(const Tecnico *tecnico)
{
    int i;

    printf("%-4u %-28.28s %-11s %-8s ", tecnico->id_tecnico, tecnico->nome_completo,
           tecnico->cpf, tecnico->ativo ? "ativo" : "inativo");
    for (i = 0; i < tecnico->qtd_especialidades; i++) {
        printf("%s%s", i > 0 ? ", " : "", tecnico->especialidades[i]);
    }
    printf("\n");
}

static void imprimir_cabecalho(void)
{
    printf("%-4s %-28s %-11s %-8s %s\n", "Id", "Nome", "CPF", "Situacao", "Especialidades");
}

void tecnicos_inicializar(CadastroTecnicos *cad)
{
    if (cad != NULL) {
        cad->quantidade = 0;
        cad->proximo_id = 1;
    }
}

ResultadoTecnico tecnicos_inserir(CadastroTecnicos *cad, const char *nome,
                                  const char *cpf, const char *telefone,
                                  const char *email, const char *especialidade,
                                  unsigned int *id_gerado)
{
    Tecnico *novo;

    if (cad == NULL || texto_vazio(nome) || !cpf_valido(cpf) || texto_vazio(telefone) ||
        texto_vazio(email) || texto_vazio(especialidade)) {
        return TECNICO_ERRO_PARAMETRO;
    }
    if (cad->quantidade == MAX_TECNICOS) {
        return TECNICO_ERRO_CHEIO;
    }
    if (tecnicos_buscar_por_cpf(cad, cpf) != NULL) {
        return TECNICO_ERRO_CPF_DUPLICADO;
    }

    novo = &cad->itens[cad->quantidade];
    novo->id_tecnico = cad->proximo_id;
    copiar_texto(novo->nome_completo, nome, TAM_NOME_TECNICO);
    copiar_texto(novo->cpf, cpf, TAM_CPF);
    copiar_texto(novo->telefone, telefone, TAM_TELEFONE);
    copiar_texto(novo->email, email, TAM_EMAIL);
    novo->ativo = true;
    copiar_texto(novo->especialidades[0], especialidade, TAM_ESPECIALIDADE);
    novo->qtd_especialidades = 1;

    cad->quantidade++;
    cad->proximo_id++;
    if (id_gerado != NULL) {
        *id_gerado = novo->id_tecnico;
    }
    return TECNICO_OK;
}

ResultadoTecnico tecnicos_remover(CadastroTecnicos *cad, unsigned int id)
{
    int pos, i;

    if (cad == NULL) {
        return TECNICO_ERRO_PARAMETRO;
    }
    if (cad->quantidade == 0) {
        return TECNICO_ERRO_VAZIO;
    }
    pos = posicao_do_tecnico(cad, id);
    if (pos == -1) {
        return TECNICO_ERRO_NAO_ENCONTRADO;
    }

    for (i = pos; i < cad->quantidade - 1; i++) {
        cad->itens[i] = cad->itens[i + 1];
    }
    cad->quantidade--;
    return TECNICO_OK;
}

const Tecnico *tecnicos_buscar_por_id(const CadastroTecnicos *cad, unsigned int id)
{
    int pos;

    if (cad == NULL || cad->quantidade == 0) {
        return NULL;
    }
    pos = posicao_do_tecnico(cad, id);
    if (pos == -1) {
        return NULL;
    }
    return &cad->itens[pos];
}

const Tecnico *tecnicos_buscar_por_cpf(const CadastroTecnicos *cad, const char *cpf)
{
    int i;

    if (cad == NULL || cpf == NULL) {
        return NULL;
    }
    for (i = 0; i < cad->quantidade; i++) {
        if (strcmp(cad->itens[i].cpf, cpf) == 0) {
            return &cad->itens[i];
        }
    }
    return NULL;
}

ResultadoTecnico tecnicos_atualizar_contato(CadastroTecnicos *cad, unsigned int id,
                                            const char *telefone, const char *email)
{
    Tecnico *tecnico;
    ResultadoTecnico resultado;

    if ((telefone != NULL && telefone[0] == '\0') || (email != NULL && email[0] == '\0')) {
        return TECNICO_ERRO_PARAMETRO;
    }
    resultado = localizar(cad, id, &tecnico);
    if (resultado != TECNICO_OK) {
        return resultado;
    }
    if (telefone != NULL) {
        copiar_texto(tecnico->telefone, telefone, TAM_TELEFONE);
    }
    if (email != NULL) {
        copiar_texto(tecnico->email, email, TAM_EMAIL);
    }
    return TECNICO_OK;
}

ResultadoTecnico tecnicos_definir_ativo(CadastroTecnicos *cad, unsigned int id, bool ativo)
{
    Tecnico *tecnico;
    ResultadoTecnico resultado = localizar(cad, id, &tecnico);

    if (resultado != TECNICO_OK) {
        return resultado;
    }
    tecnico->ativo = ativo;
    return TECNICO_OK;
}

ResultadoTecnico tecnicos_adicionar_especialidade(CadastroTecnicos *cad, unsigned int id,
                                                  const char *especialidade)
{
    Tecnico *tecnico;
    ResultadoTecnico resultado;

    if (texto_vazio(especialidade)) {
        return TECNICO_ERRO_PARAMETRO;
    }
    resultado = localizar(cad, id, &tecnico);
    if (resultado != TECNICO_OK) {
        return resultado;
    }
    if (tecnico->qtd_especialidades == MAX_ESPECIALIDADES ||
        posicao_da_especialidade(tecnico, especialidade) != -1) {
        return TECNICO_ERRO_ESPECIALIDADE;
    }
    copiar_texto(tecnico->especialidades[tecnico->qtd_especialidades], especialidade,
                 TAM_ESPECIALIDADE);
    tecnico->qtd_especialidades++;
    return TECNICO_OK;
}

ResultadoTecnico tecnicos_remover_especialidade(CadastroTecnicos *cad, unsigned int id,
                                                const char *especialidade)
{
    Tecnico *tecnico;
    ResultadoTecnico resultado;
    int pos, i;

    if (texto_vazio(especialidade)) {
        return TECNICO_ERRO_PARAMETRO;
    }
    resultado = localizar(cad, id, &tecnico);
    if (resultado != TECNICO_OK) {
        return resultado;
    }
    pos = posicao_da_especialidade(tecnico, especialidade);
    if (pos == -1 || tecnico->qtd_especialidades == 1) {
        return TECNICO_ERRO_ESPECIALIDADE;
    }

    for (i = pos; i < tecnico->qtd_especialidades - 1; i++) {
        strcpy(tecnico->especialidades[i], tecnico->especialidades[i + 1]);
    }
    tecnico->qtd_especialidades--;
    return TECNICO_OK;
}

int tecnicos_listar_todos(const CadastroTecnicos *cad)
{
    int i;

    if (cad == NULL || cad->quantidade == 0) {
        printf("Nenhum tecnico cadastrado.\n");
        return 0;
    }
    imprimir_cabecalho();
    for (i = 0; i < cad->quantidade; i++) {
        imprimir_linha(&cad->itens[i]);
    }
    return cad->quantidade;
}

int tecnicos_listar_ativos(const CadastroTecnicos *cad)
{
    int i, impressos = 0;

    if (cad != NULL) {
        for (i = 0; i < cad->quantidade; i++) {
            if (cad->itens[i].ativo) {
                if (impressos == 0) {
                    imprimir_cabecalho();
                }
                imprimir_linha(&cad->itens[i]);
                impressos++;
            }
        }
    }
    if (impressos == 0) {
        printf("Nenhum tecnico ativo.\n");
    }
    return impressos;
}

int tecnicos_listar_por_especialidade(const CadastroTecnicos *cad,
                                      const char *especialidade)
{
    int i, impressos = 0;

    if (cad != NULL && !texto_vazio(especialidade)) {
        for (i = 0; i < cad->quantidade; i++) {
            const Tecnico *tecnico = &cad->itens[i];

            if (tecnico->ativo && posicao_da_especialidade(tecnico, especialidade) != -1) {
                if (impressos == 0) {
                    imprimir_cabecalho();
                }
                imprimir_linha(tecnico);
                impressos++;
            }
        }
    }
    if (impressos == 0) {
        printf("Nenhum tecnico ativo com essa especialidade.\n");
    }
    return impressos;
}

int tecnicos_quantidade(const CadastroTecnicos *cad)
{
    if (cad == NULL) {
        return 0;
    }
    return cad->quantidade;
}

bool tecnicos_cheio(const CadastroTecnicos *cad)
{
    if (cad == NULL) {
        return true;
    }
    return cad->quantidade == MAX_TECNICOS;
}

void tecnico_imprimir(const Tecnico *tecnico)
{
    int i;

    if (tecnico == NULL) {
        return;
    }
    printf("Id ................: %u\n", tecnico->id_tecnico);
    printf("Nome ..............: %s\n", tecnico->nome_completo);
    printf("CPF ...............: %s\n", tecnico->cpf);
    printf("Telefone ..........: %s\n", tecnico->telefone);
    printf("E-mail ............: %s\n", tecnico->email);
    printf("Situacao ..........: %s\n", tecnico->ativo ? "ativo" : "inativo");
    printf("Especialidades ....: ");
    for (i = 0; i < tecnico->qtd_especialidades; i++) {
        printf("%s%s", i > 0 ? ", " : "", tecnico->especialidades[i]);
    }
    printf("\n");
}
