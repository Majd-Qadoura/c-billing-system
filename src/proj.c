/**
 * Sistema de facturacao de produtos.
 * @file proj.c
 * @author Majd Qadoura (ist1117976)
 */
#include "proj.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Arredonda um valor em euros para duas casas decimais
 * @param x Valor a arredondar
 * @return Valor arredondado aos centimos
 */
double arredonda(double x) {
  long long centimos = (long long)(x * 100.0 + 0.5000001);
  return centimos / 100.0;
}

/**
 * Verifica se uma string é um NIF valido (exactamente 9 digitos)
 * @param str String a validar
 * @return 1 se valido, 0 caso contrario
 */
int e_nif_valido(const char *str) {
  /*Verifica logo o tamanho*/
  if (strlen(str) != NIF_LEN)
    return 0;
  /*Verifica que os caracteres são números*/
  for (int i = 0; i < NIF_LEN; i++)
    if (str[i] < '0' || str[i] > '9')
      return 0;
  return 1;
}

/**
 * Verifica se uma string e composta apenas por digitos
 * @param str String a validar
 * @return 1 se todos os caracteres sao digitos, 0 caso contrario
 */
int e_so_digitos(const char *str) {
  if (str[0] == '\0')
    return 0;
  /*Falha se encontrar algum simbolo ou letra*/
  for (int i = 0; str[i] != '\0'; i++)
    if (str[i] < '0' || str[i] > '9')
      return 0;
  return 1;
}

/**
 * Copia src para dest removendo enters, espacos iniciais e aspas delimitadoras
 * @param src String de origem
 * @param dest Buffer de destino
 */
void extrai_nome(const char *src, char *dest) {
  int len;
  strcpy(dest, src);
  /*strcspn encontra a posiçao do primeiro enter que encontrar*/
  dest[strcspn(dest, "\r\n")] = '\0';

  int ini = 0;
  /*Conta número de espaços ou tabs desde o inicio*/
  while (dest[ini] == ' ' || dest[ini] == '\t')
    ini++;
  /*memmove copia dest+ini para dest com tamanho strlen+1*/
  if (ini > 0)
    memmove(dest, dest + ini, strlen(dest + ini) + 1);
  /*Remove as aspas */
  len = strlen(dest);
  if (len >= 2 && dest[0] == '"' && dest[len - 1] == '"') {
    dest[len - 1] = '\0';
    memmove(dest, dest + 1, strlen(dest + 1) + 1);
  }
}

/**
 * Verifica se o codigo EAN e matematicamente valido (EAN-8 ou EAN-13)
 * @param ean String com o codigo a validar
 * @return 1 se valido, 0 caso contrario
 */
int valida_ean(char ean[]) {
  int len = strlen(ean);
  /*Aceita apenas padroes de 8 ou 13 digitos*/
  if (len != 8 && len != 13)
    return 0;
  /*Verifica que sao todos digitos*/
  for (int i = 0; i < len; i++) {
    if (ean[i] < '0' || ean[i] > '9')
      return 0;
  }
  /*Vai ao penultimo digito e converte char para numero*/
  int soma = 0;
  for (int i = 0; i < len - 1; i++) {
    int digito = ean[i] - '0';
    /*Se for par soma e se for impar soma o triplo*/
    if (i % 2 == 0)
      soma += digito;
    else
      soma += digito * 3;
  }
  /*Calcula usando formula e verifica controlo*/
  int calculado = (10 - (soma % 10)) % 10;
  int digito_controlo = ean[len - 1] - '0';
  return digito_controlo == calculado;
}

/**
 * Devolve a taxa de IVA da classe indicada, ou -1 se não existir
 * @param classe Letra da categoria de IVA
 * @param s Ponteiro para o sistema
 * @return Taxa em percentagem, ou -1 se invalida
 */
int obtem_taxa_iva(char classe, Sistema *s) {
  /*Verifica que letra é maiuscula*/
  if (classe < 'A' || classe > 'Z')
    return -1;
  return s->tabela_iva[classe - 'A'].taxa;
}

/**
 * Verifica se texto corresponde ao padrao com wildcards '*' e '?'
 * @param texto String a comparar
 * @param padrao Padrao com wildcards
 * @return 1 se corresponde, 0 caso contrario
 */
int match_pattern(const char *texto, const char *padrao) {
  /*Se o padrão acabou, o texto acabou*/
  if (*padrao == '\0')
    return *texto == '\0';
  /*Se for '*' avança no padrão ou usa um caracter*/
  if (*padrao == '*') {
    return match_pattern(texto, padrao + 1) ||
           (*texto != '\0' && match_pattern(texto + 1, padrao));
  }
  /*Se texto acabou mas padrão não,falha*/
  if (*texto == '\0')
    return 0;
  /*Se for '?' ou caracteres iguais avança nos dois*/
  if (*padrao == '?' || *padrao == *texto)
    return match_pattern(texto + 1, padrao + 1);
  return 0;
}

/**
 * Procura um produto pelo EAN no catalogo
 * @param s Ponteiro para o sistema
 * @param ean Codigo EAN a procurar
 * @return Indice do produto, ou -1 se nao encontrado
 */
int procura_produto(Sistema *s, const char *ean) {
  /*Procura pelo catálogo para encontrar igual ao EAN */
  for (int i = 0; i < s->total_produtos; i++) {
    if (strcmp(s->catalogo[i].ean, ean) == 0)
      return i;
  }
  return -1;
}

/**
 * Garante que o catalogo tem espaco para mais um produto
 * @param s Ponteiro para o sistema
 */
void garante_espaco_catalogo(Sistema *s) {
  /*se o array encheu, duplica o tamanho e realloc memoria*/
  if (s->total_produtos >= s->capacidade_catalogo) {
    s->capacidade_catalogo *= 2;
    s->catalogo = (Produto *)realloc(s->catalogo,
                                     s->capacidade_catalogo * sizeof(Produto));
  }
}

/**
 * Garante que o historico de faturas tem espaco para mais uma fatura
 * @param s Ponteiro para o sistema
 */
void garante_espaco_faturas(Sistema *s) {
  /*se o array encheu, duplica o tamanho e realloc memoria*/
  if (s->total_faturas >= s->capacidade_faturas) {
    s->capacidade_faturas *= 2;
    s->historico_faturas = (Fatura *)realloc(
        s->historico_faturas, s->capacidade_faturas * sizeof(Fatura));
  }
}

/**
 * Calcula o preco com IVA de um produto
 * @param s Ponteiro para o sistema
 * @param idx Indice do produto
 * @return Preco total com IVA arredondado
 */
double calcula_preco_com_iva(Sistema *s, int idx) {
  /*Iva do produto e subtraio A para ter indice*/
  int taxa = s->tabela_iva[s->catalogo[idx].iva - 'A'].taxa;
  /*Multiplica o preço pela quantidade o cesto*/
  double bruto = s->catalogo[idx].preco * s->catalogo[idx].no_cesto;
  return arredonda(bruto * (1.0 + taxa / 100.0));
}

/**
 * Imprime uma linha de produto no formato do cesto
 * @param s Ponteiro para o sistema
 * @param idx Indice do produto
 */
void imprime_cesto_produto(Sistema *s, int idx) {
  double preco_com_iva = calcula_preco_com_iva(s, idx);
  printf("%c %.2f %d %.2f %s\n", s->catalogo[idx].iva, s->catalogo[idx].preco,
         s->catalogo[idx].no_cesto, preco_com_iva, s->catalogo[idx].descricao);
}

/**
 * Imprime uma linha de produto no formato da listagem
 * @param s Ponteiro para o sistema
 * @param i Indice do produto
 */
void imprime_produto_listagem(Sistema *s, int i) {
  /* Imprime a quantidade vendida + o que já está reservado */
  printf("%s %c %.2f %d %d %s\n", s->catalogo[i].ean, s->catalogo[i].iva,
         s->catalogo[i].preco,
         s->catalogo[i].vendidos + s->catalogo[i].no_cesto,
         s->catalogo[i].stock, s->catalogo[i].descricao);
}

/**
 * Verifica se um nome e valido (comeca por letra)
 * @param nome String do nome
 * @return 1 se valido, 0 caso contrario
 */
int valida_nome(const char *nome) {
  if (nome[0] == '\0')
    return 0;
  /*Nome tem que começar com letra ou letra acentuada*/
  if ((nome[0] >= 'a' && nome[0] <= 'z') ||
      (nome[0] >= 'A' && nome[0] <= 'Z') || (unsigned char)nome[0] >= 128)
    return 1;
  return 0;
}

/**
 * Le uma linha de input e extrai a descricao a partir do buffer parcial
 * @param desc Buffer de destino para a descricao
 * @return Comprimento da descricao
 */
int le_descricao(char *desc) {
  char buffer[MAX_INPUT];
  /*Guarda input*/
  fgets(buffer, sizeof(buffer), stdin);
  /*Conta espaços e tabs iniciais*/
  int inicio = 0;
  while (buffer[inicio] == ' ' || buffer[inicio] == '\t')
    inicio++;
  /*Copia o buffer sem espaços para desc*/
  strcpy(desc, buffer + inicio);
  /*Remove enter no final*/
  int len = strlen(desc);
  if (len > 0 && desc[len - 1] == '\n')
    desc[len - 1] = '\0';
  return strlen(desc);
}

/**
 * Valida os campos de input do comando p
 * @return 1 se valido, 0 caso contrario (ja imprime o erro)
 */
int valida_input_p(char *ean, char iva, double preco, int qtd, char *desc,
                   Sistema *s) {
  if (!valida_ean(ean)) {
    printf("invalid ean\n");
    return 0;
  }
  if (obtem_taxa_iva(iva, s) == -1) {
    printf("invalid iva\n");
    return 0;
  }
  if (preco <= 0.0) {
    printf("invalid price\n");
    return 0;
  }
  if (qtd < 0) {
    printf("invalid quantity\n");
    return 0;
  }
  unsigned char primeira_letra = (unsigned char)desc[0];
  if (strlen(desc) == 0 || strlen(desc) > 50 ||
      (!(primeira_letra >= 'A' && primeira_letra <= 'Z') &&
       primeira_letra < 128)) {
    printf("invalid description\n");
    return 0;
  }
  return 1;
}

/* --- COMANDOS --- */
/**
 * Comando P- Adiciona um produto novo ou actualiza o stock e dados de um
 * existente
 * @param s Ponteiro para o sistema
 */
void comando_p(Sistema *s) {
  char ean[100], iva, desc[MAX_INPUT];
  double preco;
  int qtd, j;
  /*Lê os argumentos e depois le_descricao*/
  scanf(" %s %c %lf %d", ean, &iva, &preco, &qtd), le_descricao(desc);
  /*Faz validações*/
  if (!valida_input_p(ean, iva, preco, qtd, desc, s))
    return;
  /*Se o produto ja existe */
  if ((j = procura_produto(s, ean)) >= 0) {
    /*E está no cesto, o preço não pode mudar*/
    if (s->catalogo[j].no_cesto > 0 && s->catalogo[j].preco != preco)
      return (void)printf("product in use\n");
    /*Aumenta stock e atualiza o resto*/
    s->catalogo[j].stock += qtd;
    s->catalogo[j].iva = iva;
    s->catalogo[j].preco = preco;
    strcpy(s->catalogo[j].descricao, desc);
    return (void)printf("%d\n", s->catalogo[j].stock);
  }
  /*Limite de produtos*/
  if (s->total_produtos >= MAX_PRODUTOS)
    return (void)printf("invalid product\n");
  /*Produto novo, cria-o e atualiza dados*/
  garante_espaco_catalogo(s);
  Produto *novo = &s->catalogo[s->total_produtos++];
  strcpy(novo->ean, ean);
  novo->iva = iva;
  novo->preco = preco;
  novo->stock = qtd;
  novo->vendidos = novo->no_cesto = 0;
  strcpy(novo->descricao, desc);
  printf("%d\n", novo->stock);
}

/**
 * Lista todos os produtos com stock ou os que correspondem ao padrao
 * @param s Ponteiro para o sistema
 * @param padrao Padrao a corresponder, ou NULL para todos
 * @return Numero de produtos impressos
 */
int lista_produtos_padrao(Sistema *s, const char *padrao) {
  int impressos = 0;
  for (int i = 0; i < s->total_produtos; i++) {
    /*Se tiver stock e padrão for nulo ou bater certo imprime listagem*/
    if (s->catalogo[i].stock > 0 &&
        (padrao == NULL || match_pattern(s->catalogo[i].ean, padrao))) {
      imprime_produto_listagem(s, i);
      impressos++;
    }
  }
  return impressos;
}

/**
 * Comando 'l': Lista produtos cujo EAN corresponda ao padrao indicado
 * @param s Ponteiro para o sistema
 */
void comando_l(Sistema *s) {
  char linha[MAX_INPUT];
  fgets(linha, sizeof(linha), stdin);
  /*strtok Separa a linha em varios tokens usando os espaços*/
  char *token = strtok(linha, " \n\t");
  /*Se não há padrao,lista tudo e se nao há prdoutos dá erro*/
  if (token == NULL) {
    if (lista_produtos_padrao(s, NULL) == 0)
      printf("*: no such product\n");
    return;
  }
  /*Lista para cada token(padrao) */
  while (token != NULL) {
    if (lista_produtos_padrao(s, token) == 0)
      printf("%s: no such product\n", token);
    /*Avança para o próximo token*/
    token = strtok(NULL, " \n\t");
  }
}

/**
 * Lista o conteudo do cesto ordenado por EAN
 * @param s Ponteiro para o sistema
 */
void lista_cesto(Sistema *s) {
  int indices_cesto[s->total_produtos];
  int num_no_cesto = 0;
  /*Guarda os indices que estão no cesto*/
  for (int i = 0; i < s->total_produtos; i++) {
    if (s->catalogo[i].no_cesto > 0) {
      indices_cesto[num_no_cesto] = i;
      num_no_cesto++;
    }
  }
  /* Insertion sort por EAN */
  /*Começa no segundo elemento*/
  for (int i = 1; i < num_no_cesto; i++) {
    /*Escolhe o elemento atual*/
    int chave = indices_cesto[i];
    /*Compara com o elemento anterior*/
    int j = i - 1;
    /*Se o elemento da esquerda é maior tem que trocar*/
    while (j >= 0 && strcmp(s->catalogo[indices_cesto[j]].ean,
                            s->catalogo[chave].ean) > 0) {
      /*Faz o shift */
      indices_cesto[j + 1] = indices_cesto[j];
      j--;
    }
    /*Insere o elemento na posicao correta*/
    indices_cesto[j + 1] = chave;
  }
  /*Imprime pela ordem de EAN*/
  for (int i = 0; i < num_no_cesto; i++)
    imprime_cesto_produto(s, indices_cesto[i]);
}

/**
 * Adiciona ou remove um produto do cesto
 * @param s Ponteiro para o sistema
 * @param arg1 Primeiro argumento (quantidade ou EAN)
 * @param arg2 Segundo argumento (EAN ou NULL)
 */
void altera_cesto(Sistema *s, char *arg1, char *arg2) {
  int qtd = 1;
  char *ean;
  /*Se só usaram um argumento o EAN é arg1 e qtd é 1*/
  if (arg2 == NULL) {
    ean = arg1;
  } else {
    /*qtd é arg1 e EAN arg2*/
    sscanf(arg1, "%d", &qtd);
    ean = arg2;
  }
  if (!valida_ean(ean)) {
    printf("invalid ean\n");
    return;
  }
  int idx = procura_produto(s, ean);
  if (idx == -1) {
    printf("%s: no such product\n", ean);
    return;
  }
  /*Se for negativo não dá para tirar mais do que tenho*/
  if (qtd < 0 && s->catalogo[idx].no_cesto < -qtd) {
    printf("invalid quantity\n");
    return;
  }
  /*Se for positivo não consigo meter mais do que tenho no stock*/
  if (qtd > 0 && s->catalogo[idx].stock < qtd) {
    printf("no stock\n");
    return;
  }
  /*Atualiza valores das variaveis*/
  s->catalogo[idx].stock -= qtd;
  s->catalogo[idx].no_cesto += qtd;
  imprime_cesto_produto(s, idx);
}

/**
 * Comando 'a': Lista o cesto, adiciona ou remove produtos do cesto de compras
 * @param s Ponteiro para o sistema
 */
void comando_a(Sistema *s) {
  char linha[MAX_INPUT];
  if (fgets(linha, sizeof(linha), stdin) == NULL)
    return;
  char *arg1 = strtok(linha, " \n\t");
  /*Se não houver argumentos lista tudo*/
  if (arg1 == NULL) {
    lista_cesto(s);
    return;
  }
  /*Se há argumentos lê o segundo e altera o cesto*/
  char *arg2 = strtok(NULL, " \n\t");
  altera_cesto(s, arg1, arg2);
}

/**
 * Comando 'r': Mostra o resumo do sistema ou de um produto especifico
 * @param s Ponteiro para o sistema
 */
void comando_r(Sistema *s) {
  char linha[MAX_INPUT];
  fgets(linha, sizeof(linha), stdin);
  char *ean = strtok(linha, " \n\t");
  /*Se não houver argumentos dá resumo global com tabela de iva*/
  if (ean == NULL) {
    printf("%d %d %.2f\n", s->total_items_vendidos, s->total_faturas_emitidas,
           s->total_montante);
    for (int i = 0; i < 26; i++) {
      if (s->tabela_iva[i].taxa != -1)
        printf("%c %d%%\n", s->tabela_iva[i].classe, s->tabela_iva[i].taxa);
    }
    return;
  }
  /*Há EAN logo resumo desse produto especifico*/
  if (!valida_ean(ean)) {
    printf("invalid ean\n");
    return;
  }
  int i = procura_produto(s, ean);
  /*Se o produto existe */
  if (i >= 0) {
    printf("%d %d %s\n", s->catalogo[i].stock,
           s->catalogo[i].vendidos + s->catalogo[i].no_cesto,
           s->catalogo[i].descricao);
    return;
  }
  printf("%s: no such product\n", ean);
}

/**
 * Interpreta o NIF e o nome do cliente a partir da linha de input
 * @param linha Linha de input
 * @param nif_buffer Buffer para guardar o NIF
 * @param nome_buffer Buffer para guardar o nome
 */
void interpreta_cliente(const char *linha, char *nif_buffer,
                        char *nome_buffer) {
  char tok1[MAX_INPUT], resto[MAX_INPUT] = "";
  strcpy(nif_buffer, NIF_DEFAULT);
  strcpy(nome_buffer, NOME_DEFAULT);
  /*Avança nos espaços e tabs até encontrar o primeiro argumento*/
  int inicio = 0;
  while (linha[inicio] == ' ' || linha[inicio] == '\t')
    inicio++;
  /*Se não houver argumento mantem os valores default*/
  if (linha[inicio] == '\n' || linha[inicio] == '\0')
    return;
  /*Separa a linha em dois, o tok1 e o resto*/
  int lidos = sscanf(linha + inicio, "%s %[^\n]", tok1, resto);
  /* 1:Token de 9 caracteres que não é NIF valido (tem letras) */
  if (lidos >= 1 && strlen(tok1) == NIF_LEN && !e_nif_valido(tok1)) {
    nif_buffer[0] = '\0';
    /*Trata o NIF como nome*/
    strcpy(nome_buffer, tok1);
    return;
  }
  /* 2:Token so de digitos tratado como tentativa de NIF */
  if (lidos >= 1 && e_so_digitos(tok1)) {
    if (!e_nif_valido(tok1) || tok1[0] == '0') {
      nif_buffer[0] = '\0';
      strcpy(nome_buffer, tok1);
      return;
    }
    /* NIF valido */
    strcpy(nif_buffer, tok1);
    if (strlen(resto) > 0)
      extrai_nome(resto, nome_buffer);
    else
      /* NIF dado mas sem nome: nome fica vazio para dar erro */
      nome_buffer[0] = '\0';
  } else if (lidos >= 1)
    /* 3: Não é digitos: trata tudo como nome */
    extrai_nome(linha + inicio, nome_buffer);
}

/**
 * Calcula o total do cesto e marca os produtos como vendidos
 * @param s Ponteiro para o sistema
 * @param num_produtos Ponteiro para guardar o numero de produtos
 * @return Valor total pago com IVA
 */
double processa_cesto(Sistema *s, int *num_produtos) {
  *num_produtos = 0;
  double valor_pago = 0.0;
  /*Percorre o cesto e processa a compra*/
  for (int i = 0; i < s->total_produtos; i++) {
    if (s->catalogo[i].no_cesto > 0) {
      *num_produtos += s->catalogo[i].no_cesto;
      int taxa = s->tabela_iva[s->catalogo[i].iva - 'A'].taxa;
      double preco_bruto = s->catalogo[i].preco * s->catalogo[i].no_cesto;
      valor_pago += arredonda(preco_bruto * (1.0 + taxa / 100.0));
      /*Atualiza os contadores de vendidos*/
      s->catalogo[i].vendidos += s->catalogo[i].no_cesto;
      s->total_items_vendidos += s->catalogo[i].no_cesto;
    }
  }
  return valor_pago;
}

/**
 * Comando 'f': Fatura o cesto atual, regista a fatura e esvazia o cesto
 * @param s Ponteiro para o sistema
 */
void comando_f(Sistema *s) {
  char linha[MAX_INPUT], nif_buffer[10], nome_buffer[MAX_INPUT];
  if (fgets(linha, sizeof(linha), stdin) == NULL)
    return;
  interpreta_cliente(linha, nif_buffer, nome_buffer);
  /* NIF invalido: nif_buffer vazio e nome_buffer tem o token invalido */
  if (nif_buffer[0] == '\0') {
    printf("%s: no such nif\n", nome_buffer);
    return;
  }
  if (!valida_nome(nome_buffer)) {
    printf("invalid name\n");
    return;
  }
  /*Processa o cesto e preenche a fatura nova*/
  int num_produtos;
  double valor_pago = processa_cesto(s, &num_produtos);
  garante_espaco_faturas(s);
  /*Aponta para a próxima posição livre no histórico*/
  Fatura *nova = &s->historico_faturas[s->total_faturas];
  /*Cria ID novo*/
  nova->id = s->proximo_id_fatura++;
  strcpy(nova->nif, nif_buffer);
  nova->nome = (char *)malloc(strlen(nome_buffer) + 1);
  strcpy(nova->nome, nome_buffer);
  nova->num_produtos = num_produtos;
  nova->valor_total = valor_pago;
  /*Atualiza variaveis globais*/
  s->total_faturas++;
  s->total_faturas_emitidas++;
  s->total_montante += valor_pago;
  printf("%d %.2f %d\n", num_produtos, valor_pago, nova->id);
  /*Remove todos os produtos do cesto*/
  for (int i = 0; i < s->total_produtos; i++)
    s->catalogo[i].no_cesto = 0;
}

/**
 * Remove stock de um produto pelo EAN
 * @param s Ponteiro para o sistema
 * @param ean Codigo EAN do produto
 * @param arg2 Quantidade a remover como string
 */
void remove_stock(Sistema *s, char *ean, char *arg2) {
  int qtd;
  /*Lê a string e converte em int e guarda em qtd*/
  sscanf(arg2, "%d", &qtd);
  if (!valida_ean(ean)) {
    printf("invalid ean\n");
    return;
  }
  int idx = procura_produto(s, ean);
  if (idx == -1) {
    printf("%s: no such product\n", ean);
    return;
  }
  /*Se estiver no cesto nao deixa apagar*/
  if (s->catalogo[idx].no_cesto > 0) {
    printf("product in use\n");
    return;
  }
  if (qtd <= 0 || qtd > s->catalogo[idx].stock) {
    printf("invalid quantity\n");
    return;
  }
  /*Retira o stock e imprime o resultado*/
  s->catalogo[idx].stock -= qtd;
  printf("%d %s\n", s->catalogo[idx].stock, s->catalogo[idx].descricao);
  /*Se o stock é zero remove do catalogo*/
  if (s->catalogo[idx].stock == 0) {
    for (int i = idx; i < s->total_produtos - 1; i++)
      /*Move todos od produtos para a esquerda*/
      s->catalogo[i] = s->catalogo[i + 1];
    s->total_produtos--;
  }
}

/**
 * Apaga uma fatura do historico pelo ID
 * @param s Ponteiro para o sistema
 * @param arg1 ID da fatura como string
 */
void apaga_fatura(Sistema *s, char *arg1) {
  int id_apagar;
  /*Transforma id em int*/
  sscanf(arg1, "%d", &id_apagar);
  int idx = -1;
  /*Procura pela fatura a apagar*/
  for (int i = 0; i < s->total_faturas; i++) {
    if (s->historico_faturas[i].id == id_apagar) {
      idx = i;
      break;
    }
  }
  /*Não encontrou fatura*/
  if (idx == -1) {
    printf("%s: no such invoice\n", arg1);
    return;
  }
  /*Reverte efeito da fatura a apagar nas variaveis */
  s->total_items_vendidos -= s->historico_faturas[idx].num_produtos;
  s->total_montante -= s->historico_faturas[idx].valor_total;
  /*Informaçao da fatura apagada*/
  printf("%.2f %s %s\n", s->historico_faturas[idx].valor_total,
         s->historico_faturas[idx].nif, s->historico_faturas[idx].nome);
  /*Liberta memória do nome*/
  free(s->historico_faturas[idx].nome);
  /*Remove fatura do array e move tudo para a esquerda */
  for (int i = idx; i < s->total_faturas - 1; i++)
    s->historico_faturas[i] = s->historico_faturas[i + 1];
  s->total_faturas--;
}

/**
 * Comando 'd': Remove stock de um produto ou apaga uma fatura do historico
 * @param s Ponteiro para o sistema
 */
void comando_d(Sistema *s) {
  char linha[MAX_INPUT];
  if (fgets(linha, sizeof(linha), stdin) == NULL)
    return;
  char *arg1 = strtok(linha, " \n\t");
  if (arg1 == NULL)
    return;
  /*Se houver arg2(qtd) remove stock do produto com arg1(EAN) */
  char *arg2 = strtok(NULL, " \n\t");
  if (arg2 != NULL)
    remove_stock(s, arg1, arg2);
  else
    /*Se só houver arg1(ID) apaga fatura com esse ID*/
    apaga_fatura(s, arg1);
}

/**
 * Lista faturas de um cliente especifico
 * @param s Ponteiro para o sistema
 * @param linha Linha de input com o nome do cliente
 * @param inicio Posicao inicial na linha
 */
void lista_faturas_cliente(Sistema *s, const char *linha, int inicio) {
  char nome_proc[MAX_INPUT];
  /*Extrai o nome do cliente*/
  extrai_nome(linha + inicio, nome_proc);
  /*Valida nome*/
  if (!valida_nome(nome_proc)) {
    printf("invalid name\n");
    return;
  }
  int encontrou = 0;
  /*Procura por faturas com o nome do cliente e imprime-as caso existam*/
  for (int i = 0; i < s->total_faturas; i++) {
    if (strcmp(s->historico_faturas[i].nome, nome_proc) == 0) {
      printf("%d %.2f %s\n", s->historico_faturas[i].id,
             s->historico_faturas[i].valor_total, s->historico_faturas[i].nome);
      encontrou = 1;
    }
  }
  if (!encontrou)
    printf("%s: no such client\n", nome_proc);
}

/**
 * Lista todas as faturas ordenadas por nome e depois por ID
 * @param s Ponteiro para o sistema
 */
void lista_faturas_todas(Sistema *s) {
  int n = s->total_faturas;
  /*Ordem guarda indices das faturas*/
  int ordem[n];
  /*Começa sem ordem especifica*/
  for (int i = 0; i < n; i++)
    ordem[i] = i;
  /* Insertion sort por nome, desempata por ID */
  /*Começa no segundo elemento*/
  for (int i = 1; i < n; i++) {
    /*Guarda o indice da fatura atual*/
    int chave = ordem[i];
    /*j é o indice do elemento anterior ao atual*/
    int j = i - 1;
    while (j >= 0) {
      /*Compara os nomes das faturas*/
      int cmp = strcmp(s->historico_faturas[ordem[j]].nome,
                       s->historico_faturas[chave].nome);
      /*Nome maior vem primeiro e se forem iguais o ID menor primeiro*/
      if (cmp > 0 || (cmp == 0 && s->historico_faturas[ordem[j]].id >
                                      s->historico_faturas[chave].id)) {
        /*Abre o indice*/
        ordem[j + 1] = ordem[j];
        j--;
      } else
        break;
    }
    /*Insere o elemento na posição correta*/
    ordem[j + 1] = chave;
  }
  /*Percorre a ordem já ordenada*/
  for (int i = 0; i < n; i++) {
    /*Transforma o indice ordenado em faturas e imprime-as*/
    int idx = ordem[i];
    printf("%d %.2f %s\n", s->historico_faturas[idx].id,
           s->historico_faturas[idx].valor_total,
           s->historico_faturas[idx].nome);
  }
}

/**
 * Comando c: Lista faturas do historico, opcionalmente filtradas por cliente
 * @param s Ponteiro para o sistema
 */
void comando_c(Sistema *s) {
  char linha[MAX_INPUT];
  if (fgets(linha, sizeof(linha), stdin) == NULL)
    return;
  int inicio = 0;
  /*Ignora os espaços/tabs no inicio da linha*/
  while (linha[inicio] == ' ' || linha[inicio] == '\t')
    inicio++;
  /*Se há texto significa que é o nome do cliente então lista as suas faturas*/
  if (linha[inicio] != '\n' && linha[inicio] != '\0')
    lista_faturas_cliente(s, linha, inicio);
  /*Se não há texto, lista todas as faturas*/
  else
    lista_faturas_todas(s);
}

/**
 * Descarta todos os caracteres ate ao fim da linha actual
 */
void ignora_linha() {
  int c;
  /*Busca um caracter de cada vez e descarta-os*/
  while ((c = getchar()) != '\n' && c != EOF)
    ;
}

/**
 * Inicializa o sistema com valores por defeito
 * @param s Ponteiro para o sistema
 */
void inicializa_sistema(Sistema *s) {
  /*Inicializa os contadores*/
  s->total_produtos = 0;
  s->total_faturas = 0;
  s->proximo_id_fatura = 1;
  s->capacidade_faturas = CAPACIDADE_INICIAL;
  /*Cria memória dinâmica para guardas as faturas e os produtos*/
  s->historico_faturas =
      (Fatura *)malloc(s->capacidade_faturas * sizeof(Fatura));
  s->total_montante = 0.0;
  s->total_faturas_emitidas = 0;
  s->total_items_vendidos = 0;
  s->capacidade_catalogo = CAPACIDADE_INICIAL;
  s->catalogo = (Produto *)malloc(s->capacidade_catalogo * sizeof(Produto));
  /*Limpa a tabela IVA*/
  for (int i = 0; i < 26; i++)
    s->tabela_iva[i].taxa = -1;
}

/**
 * Carrega a tabela de IVA a partir de ficheiro ou usa valores padrao
 * @param s Ponteiro para o sistema
 * @param argc Numero de argumentos
 * @param argv Argumentos da linha de comando
 */
void carrega_iva(Sistema *s, int argc, char *argv[]) {
  /*se houver ficheiro*/
  if (argc == 2) {
    /*Abre-o e lê o conteudo*/
    FILE *ficheiro = fopen(argv[1], "r");
    if (ficheiro != NULL) {
      char letra;
      int taxa;
      /*Guarda a classe e taxa de cada linha */
      while (fscanf(ficheiro, " %c %d", &letra, &taxa) == 2) {
        s->tabela_iva[letra - 'A'].classe = letra;
        s->tabela_iva[letra - 'A'].taxa = taxa;
      }
      fclose(ficheiro);
    }
  }
  /*Se não houver ficheiro extra usa a tabela padrão*/
  else {
    s->tabela_iva[0] = (Iva){'A', 0};
    s->tabela_iva[1] = (Iva){'B', 6};
    s->tabela_iva[2] = (Iva){'C', 13};
    s->tabela_iva[3] = (Iva){'D', 23};
  }
}

/**
 * Liberta toda a memoria alocada pelo sistema
 * @param s Ponteiro para o sistema
 */
void liberta_sistema(Sistema *s) {
  /*Liberta a memória de todos os nomes dos clientes*/
  for (int i = 0; i < s->total_faturas; i++)
    free(s->historico_faturas[i].nome);
  /*Liberta a memoria das faturas e do catalogo de produtos*/
  free(s->historico_faturas);
  free(s->catalogo);
}

/* --- MAIN --- */
/**
 * Funcao principal: inicializa o sistema e processa os comandos
 * @param argc Numero de argumentos da linha de comando
 * @param argv Argumentos da linha de comando
 * @return 0 em caso de sucesso
 */
// clang-format off
int main(int argc, char *argv[]) {
  Sistema s;
  inicializa_sistema(&s);
  carrega_iva(&s, argc, argv);
  char comando;
  while (scanf(" %c", &comando) == 1) {
    switch (comando) {
    case 'q': liberta_sistema(&s); return 0;
    case 'p': comando_p(&s); break;
    case 'l': comando_l(&s); break;
    case 'r': comando_r(&s); break;
    case 'a': comando_a(&s); break;
    case 'f': comando_f(&s); break;
    case 'c': comando_c(&s); break;
    case 'd': comando_d(&s); break;
    default: ignora_linha(); break;
    }
  }
  liberta_sistema(&s); return 0;
}
// clang-format on