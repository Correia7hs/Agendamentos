#include <stdio.h>
#include <time.h>
#include <string.h>
#include <unistd.h>

#define MAX_NOME 80
#define MAX_MENOR 20 //Usada para vetores menores

const char *Tipo_consulta[] = {"Normal", "Retorno"};
const char *Arquivo[] = {"paciente.dat", "agenda.dat", "temporario.dat", "lembretes.txt"};


typedef struct{
    char fixo[MAX_MENOR];
    char telefone[MAX_MENOR];
}Telefone;

typedef struct{
    char data[MAX_MENOR]; //dd/mm/aaaa
    char hora[MAX_MENOR]; //hh:mm
    int codigo_paciente;
    int tipo; //0 = Normal, 1 = Retorno (índice de Tipo_consulta)
}Agendamento;

typedef struct{
    int codigo;
    char nome[MAX_NOME];
    char convenio[MAX_MENOR];
    Telefone t;
}Paciente;



void limpar_buffer();
void limpar_linha();
void limpar_tela();
void pausar();
void garantir_arquivos();
int proximo_id(const char *arquivo_c);
void ler_texto(const char *msg, char *destino, int tamanho);
int ler_data(char *destino);
int ler_hora(char *destino);
int buscar_paciente(int codigo, Paciente *p);
int paciente_tem_consulta(int codigo);
int horario_ocupado(const char *data, const char *hora);
void cadastrar(int tipo);
void atualizar(int tipo);
void excluir(int tipo);
void listar(int tipo);
void gerar_arquivo_auxiliar();


/**
 * @brief Função para limpar o buffer do teclado
 */
void limpar_buffer(){
    int c;
    while((c = getchar()) != '\n' && c != EOF){}
}

/**
 * @brief Limpa apenas uma linha
 */
void limpar_linha()
{
    printf("\033[1A\r\033[2K");
}

/**
 * @brief Limpa a tela e posiciona o cursor no topo
 */
void limpar_tela()
{
    printf("\033[2J\033[H");
}

/**
 * @brief Espera o usuário apertar ENTER para continuar
 */
void pausar()
{
    printf("\nPressione ENTER para continuar...");
    limpar_buffer();
    limpar_tela();
}

/**
 * @brief Garantir arquivos
 *
 * A função verifica se os arquivos estão criados quando o programa inicia, se estão criados
 * o modo "ab" apenas preserva o conteúdo, mas se não existir cria o arquivo
 */
void garantir_arquivos(){
 for(int i = 0; i < 2;i++){
     FILE *f = fopen(Arquivo[i], "ab"); //se o arquivo existir ele não apaga

     if(f == NULL){
         printf("Não foi possível criar o arquivo '%s'\n", Arquivo[i]);
         continue;
        }

        fclose(f);
    }
}

/**
 * @brief Função para criar próximo id
 *
 * A função localiza o maior id dentro do arquivo, e retorna um id novo com base em: maior id + 1.
 * Se não possuir nenhum registro no arquivo, a função retorna 99 + 1, onde será o primeiro id.
 * Como o id é sempre maior que todos os existentes, nunca haverá código repetido.
 */
int proximo_id(const char *arquivo_c)
{
    FILE *arquivo = fopen(arquivo_c, "rb");
    if (arquivo == NULL)
    {
        return 100; // arquivo ainda não existe
    }

    Paciente p;
    int maior = 99;

    while (fread(&p, sizeof(p), 1, arquivo) == 1)
    {
        if (p.codigo > maior)
        {
            maior = p.codigo;
        }
    }

    fclose(arquivo);
    return maior + 1;
}

/**
 * @brief Ler qualquer input de texto do usuário
 */
void ler_texto(const char *msg, char *destino, int tamanho){
    printf("%s", msg);
    if(fgets(destino, tamanho, stdin) == NULL){
        destino[0] = '\0';
        return;
    }

    if(strchr(destino, '\n') == NULL) limpar_buffer(); //texto maior que o vetor, descarta o resto
    destino[strcspn(destino, "\n")] = '\0';
}

/**
 * @brief Ler uma data no formato dd/mm/aaaa
 *
 * Retorna 1 se a data for válida e grava em destino já formatada, ou 0 se for inválida.
 */
int ler_data(char *destino){
    char entrada[MAX_MENOR];
    int dia, mes, ano;

    ler_texto("Digite a data da consulta (dd/mm/aaaa): ", entrada, MAX_MENOR);
    if(sscanf(entrada, "%d/%d/%d", &dia, &mes, &ano) != 3) return 0;
    if(dia < 1 || dia > 31 || mes < 1 || mes > 12 || ano < 1900 || ano > 9999) return 0;

    sprintf(destino, "%02d/%02d/%04d", dia, mes, ano);
    return 1;
}

/**
 * @brief Ler uma hora no formato hh:mm
 *
 * Retorna 1 se a hora for válida e grava em destino já formatada, ou 0 se for inválida.
 */
int ler_hora(char *destino){
    char entrada[MAX_MENOR];
    int hora, minuto;

    ler_texto("Digite o horário da consulta (hh:mm): ", entrada, MAX_MENOR);
    if(sscanf(entrada, "%d:%d", &hora, &minuto) != 2) return 0;
    if(hora < 0 || hora > 23 || minuto < 0 || minuto > 59) return 0;

    sprintf(destino, "%02d:%02d", hora, minuto);
    return 1;
}

/**
 * @brief Procura um paciente pelo código no arquivo de pacientes
 *
 * Retorna 1 se encontrou (e copia os dados para p) ou 0 se não encontrou.
 */
int buscar_paciente(int codigo, Paciente *p){
    FILE *paciente = fopen(Arquivo[0], "rb");
    if(paciente == NULL) return 0;

    while(fread(p, sizeof(*p), 1, paciente) == 1){
        if(((*p).codigo == codigo)){
            fclose(paciente);
            return 1;
        }
    }

    fclose(paciente);
    return 0;
}

/**
 * @brief Verifica se o paciente possui alguma consulta agendada
 */
int paciente_tem_consulta(int codigo){
    Agendamento a;
    FILE *consulta = fopen(Arquivo[1], "rb");
    if(consulta == NULL) return 0;

    while(fread(&a, sizeof(a), 1, consulta) == 1){
        if(a.codigo_paciente == codigo){
            fclose(consulta);
            return 1;
        }
    }

    fclose(consulta);
    return 0;
}

/**
 * @brief Verifica se já existe consulta no mesmo dia e horário
 */
int horario_ocupado(const char *data, const char *hora){
    Agendamento a;
    FILE *consulta = fopen(Arquivo[1], "rb");
    if(consulta == NULL) return 0;

    while(fread(&a, sizeof(a), 1, consulta) == 1){
        if(strcmp(a.data, data) == 0 && strcmp(a.hora, hora) == 0){
            fclose(consulta);
            return 1;
        }
    }

    fclose(consulta);
    return 0;
}

/**
 * @brief Cadastro universal
 */
void cadastrar(int tipo){
    switch (tipo){
        case 1:{
            Paciente p;
            FILE *paciente = fopen(Arquivo[0], "ab");
            if(paciente == NULL){
                printf("Erro ao abrir a '%s'",Arquivo[0]);
                return;
            }

            ler_texto("Digite o nome do paciente: ", p.nome, MAX_NOME);
            ler_texto("Digite o convênio do paciente: ", p.convenio, MAX_MENOR);
            ler_texto("Digite o número do telefone fixo do paciente: ", p.t.fixo, MAX_MENOR);
            ler_texto("Digite o número de celular do paciente: ", p.t.telefone, MAX_MENOR);
            p.codigo = proximo_id(Arquivo[0]);

            fwrite(&p, sizeof(p), 1, paciente);
            fclose(paciente);

            printf("\nPaciente cadastrado com o código %d!\n", p.codigo);
            break;
        }
        case 2:{
            Agendamento a;
            Paciente p;

            printf("Digite o código do paciente: ");
            if(scanf(" %d", &a.codigo_paciente) != 1) a.codigo_paciente = -1;
            limpar_buffer();
            if(!buscar_paciente(a.codigo_paciente, &p)){
                printf("Paciente com código %d não encontrado.\n", a.codigo_paciente);
                return;
            }
            printf("Paciente: %s\n", p.nome);

            if(!ler_data(a.data)){
                printf("Data inválida! Use o formato dd/mm/aaaa.\n");
                return;
            }

            if(!ler_hora(a.hora)){
                printf("Horário inválido! Use o formato hh:mm.\n");
                return;
            }

            if(horario_ocupado(a.data, a.hora)){
                printf("Já existe uma consulta agendada em %s às %s.\n", a.data, a.hora);
                return;
            }

            do{
                printf("Tipo da consulta (1 - Normal / 2 - Retorno): ");
                if(scanf(" %d", &a.tipo) != 1) a.tipo = 0;
                limpar_buffer();
            }while(a.tipo < 1 || a.tipo > 2);
            a.tipo--; //vira índice de Tipo_consulta

            FILE *consulta = fopen(Arquivo[1], "ab");
            if(consulta == NULL){
                printf("Erro ao abrir a '%s'",Arquivo[1]);
                return;
            }

            fwrite(&a, sizeof(a), 1, consulta);
            fclose(consulta);

            printf("\nConsulta agendada para %s às %s!\n", a.data, a.hora);
            break;
        }

        default:
            printf("Opção inválida.\n");
            break;
    }

}

/**
 * @brief Atualização universal
 *
 * Localiza o registro pelo código e regrava ele na mesma posição do arquivo.
 * Deixar um campo em branco mantém o valor atual.
 */
void atualizar(int tipo){
    switch (tipo){
        case 1:{
            Paciente p;
            char entrada[MAX_NOME];
            int codigo;
            printf("Digite o código do paciente: ");
            if(scanf(" %d", &codigo) != 1) codigo = -1;
            limpar_buffer();

            FILE *paciente = fopen(Arquivo[0], "r+b");
            if(paciente == NULL){
                printf("Não foi possível abrir o arquivo '%s'",Arquivo[0]);
                return;
            }

            while(fread(&p, sizeof(p), 1, paciente) == 1){
                if(p.codigo != codigo) continue;

                printf("\nDados atuais:\n Nome: %s\n Convênio: %s\n Telefones: %s/%s\n\n",
                       p.nome, p.convenio, p.t.fixo, p.t.telefone);
                printf("(Deixe em branco para manter o valor atual)\n");

                ler_texto("Novo nome: ", entrada, MAX_NOME);
                if(entrada[0] != '\0') strcpy(p.nome, entrada);

                ler_texto("Novo convênio: ", entrada, MAX_MENOR);
                if(entrada[0] != '\0') strcpy(p.convenio, entrada);

                ler_texto("Novo telefone fixo: ", entrada, MAX_MENOR);
                if(entrada[0] != '\0') strcpy(p.t.fixo, entrada);

                ler_texto("Novo celular: ", entrada, MAX_MENOR);
                if(entrada[0] != '\0') strcpy(p.t.telefone, entrada);

                fseek(paciente, -(long)sizeof(p), SEEK_CUR); //volta para o início do registro lido
                fwrite(&p, sizeof(p), 1, paciente);
                fclose(paciente);

                printf("\nPaciente atualizado!\n");
                return;
            }

            fclose(paciente);
            printf("Paciente com código %d não encontrado.\n", codigo);
            break;
        }

        default:
            printf("Opção inválida.\n");
            break;
    }
}

/**
 * @brief Exclusão universal
 *
 * Copia todos os registros, menos o excluído, para o arquivo temporário
 * e depois substitui o arquivo original por ele.
 */
void excluir(int tipo){
    switch (tipo){
        case 1:{
            Paciente p;
            int encontrado = 0;
            int codigo;
            printf("Digite o código do paciente: ");
            if(scanf(" %d", &codigo) != 1) codigo = -1;
            limpar_buffer();

            if(paciente_tem_consulta(codigo)){
                printf("O paciente possui consultas agendadas. Exclua as consultas primeiro.\n");
                return;
            }

            FILE *paciente = fopen(Arquivo[0], "rb");
            FILE *temp = fopen(Arquivo[2], "wb");
            if(paciente == NULL || temp == NULL){
                printf("Erro ao abrir os arquivos.\n");
                if(paciente) fclose(paciente);
                if(temp) fclose(temp);
                return;
            }

            while(fread(&p, sizeof(p), 1, paciente) == 1){
                if(p.codigo == codigo) encontrado = 1;
                else fwrite(&p, sizeof(p), 1, temp);
            }

            fclose(paciente);
            fclose(temp);

            if(encontrado){
                remove(Arquivo[0]);
                rename(Arquivo[2], Arquivo[0]);
                printf("Paciente excluído!\n");
            }else{
                remove(Arquivo[2]);
                printf("Paciente com código %d não encontrado.\n", codigo);
            }
            break;
        }
        case 2:{
            Agendamento a;
            char data[MAX_MENOR], hora[MAX_MENOR];
            int encontrado = 0;

            if(!ler_data(data)){
                printf("Data inválida! Use o formato dd/mm/aaaa.\n");
                return;
            }
            if(!ler_hora(hora)){
                printf("Horário inválido! Use o formato hh:mm.\n");
                return;
            }

            FILE *consulta = fopen(Arquivo[1], "rb");
            FILE *temp = fopen(Arquivo[2], "wb");
            if(consulta == NULL || temp == NULL){
                printf("Erro ao abrir os arquivos.\n");
                if(consulta) fclose(consulta);
                if(temp) fclose(temp);
                return;
            }

            while(fread(&a, sizeof(a), 1, consulta) == 1){
                if(strcmp(a.data, data) == 0 && strcmp(a.hora, hora) == 0) encontrado = 1;
                else fwrite(&a, sizeof(a), 1, temp);
            }

            fclose(consulta);
            fclose(temp);

            if(encontrado){
                remove(Arquivo[1]);
                rename(Arquivo[2], Arquivo[1]);
                printf("Consulta excluída!\n");
            }else{
                remove(Arquivo[2]);
                printf("Nenhuma consulta em %s às %s.\n", data, hora);
            }
            break;
        }

        default:
            printf("Opção inválida.\n");
            break;
    }
}

/**
 * @brief Listagem universal
 */
void listar(int tipo){
    switch (tipo){
        case 1:{
            Paciente p;
            int total = 0;
            FILE *paciente = fopen(Arquivo[0], "rb");
            if(paciente == NULL){
                printf("Não foi possível abrir o arquivo '%s'",Arquivo[0]);
                return;
            }

            while(fread(&p, sizeof(p), 1, paciente) == 1){
                printf("Id: %d\n Nome: %s\n Convênio: %s\n Telefones: %s/%s\n\n", p.codigo, p.nome, p.convenio, p.t.fixo, p.t.telefone);
                total++;
            }

            if(total == 0) printf("Nenhum paciente cadastrado.\n");

            fclose(paciente);
            break;
        }
        case 2:{
            Agendamento a;
            Paciente p;
            int total = 0;
            FILE *consulta = fopen(Arquivo[1], "rb");
            if(consulta == NULL){
                printf("Não foi possível abrir o arquivo '%s'",Arquivo[1]);
                return;
            }

            while(fread(&a, sizeof(a), 1, consulta) == 1){
                if(!buscar_paciente(a.codigo_paciente, &p)) strcpy(p.nome, "(paciente não encontrado)");

                printf("Data: %s  Hora: %s\n Paciente: %s (Id: %d)\n Tipo: %s\n\n",
                       a.data, a.hora, p.nome, a.codigo_paciente, Tipo_consulta[a.tipo]);
                total++;
            }

            if(total == 0) printf("Nenhuma consulta agendada.\n");

            fclose(consulta);
            break;
        }

        default:
            printf("Opção inválida.\n");
            break;
    }
}

/**
 * @brief Gera o arquivo de texto usado pela aplicação de mensagens
 *
 * Cada linha contém: nome do paciente - data da consulta - horário da consulta
 */
void gerar_arquivo_auxiliar(){
    Agendamento a;
    Paciente p;
    int total = 0;

    FILE *consulta = fopen(Arquivo[1], "rb");
    if(consulta == NULL){
        printf("Não foi possível abrir o arquivo '%s'",Arquivo[1]);
        return;
    }

    FILE *lembrete = fopen(Arquivo[3], "w");
    if(lembrete == NULL){
        printf("Não foi possível criar o arquivo '%s'",Arquivo[3]);
        fclose(consulta);
        return;
    }

    while(fread(&a, sizeof(a), 1, consulta) == 1){
        if(!buscar_paciente(a.codigo_paciente, &p)) continue;

        fprintf(lembrete, "%s-%s-%s\n", p.nome, a.data, a.hora);
        total++;
    }

    fclose(consulta);
    fclose(lembrete);

    printf("Arquivo '%s' gerado com %d consulta(s).\n", Arquivo[3], total);
}



int main(){
    garantir_arquivos();
    int valido;
    int opcao;
    while(1){
        do{
         printf("----Clínica Vida 💚----\n"
                "1 - Pacientes\n"
                "2 - Consultas\n"
                "3 - Sair\n"
                "Escolha uma opção🔽\n");

         /*Testando métodos de verificar condições*/
         valido = (scanf(" %d", &opcao) == 1) && !(opcao < 1 || opcao > 3);//recebe 1 = Válido ou 0 = Inválido
         if(!valido){
             printf("Digite uma opção válida!\n");
             limpar_buffer();
            }
        }while(!valido);

        switch (opcao){

            case 1:
             limpar_tela();
             printf("1 - Cadastrar pacientes\n"
                    "2 - Atualizar pacientes\n"
                    "3 - Excluir pacientes\n"
                    "4 - Listar pacientes\n");
             scanf(" %d", &opcao);
             limpar_buffer();
             limpar_tela();
             if(opcao == 1) cadastrar(1);
             else if(opcao == 2) atualizar(1);
             else if(opcao == 3) excluir(1);
             else if(opcao == 4) listar(1);
             else printf("Opção inválida.\n");
             pausar();
             break;

            case 2:
             limpar_tela();
             printf("1 - Cadastrar consulta\n"
                    "2 - Listar consultas\n"
                    "3 - Excluir consulta\n"
                    "4 - Gerar arquivo de lembretes\n");
             scanf(" %d", &opcao);
             limpar_buffer();
             limpar_tela();
             if(opcao == 1) cadastrar(2);
             else if(opcao == 2) listar(2);
             else if(opcao == 3) excluir(2);
             else if(opcao == 4) gerar_arquivo_auxiliar();
             else printf("Opção inválida.\n");
             pausar();
             break;

            case 3:
             printf("Saindo do programa!");
             sleep(3);
             return 0;
             break;
        }
    }
}
