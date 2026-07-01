/**
 * @file proj.h
 * @author Majd Qadoura (ist1117976)
 * Ficheiro de cabeçalho com as estruturas e prototipos do sistema de faturacao.
 */

#define CAPACIDADE_INICIAL 10 /**< Tamanho inicial dos arrays dinamicos */
#define MAX_DESC 51     /**< 50 bytes de descricao mais o terminador nulo */
#define MAX_EAN 14      /**< 13 digitos de EAN mais o terminador. */
#define MAX_INPUT 65536 /**< Tamanho maximo de uma linha de input */
#define NIF_DEFAULT                                                            \
  "999999999" /**< NIF usado quando o cliente nao se identifica */
#define NOME_DEFAULT                                                           \
  "Cliente final"          /**< Nome usado quando o cliente nao se identifica */
#define NIF_LEN 9          /**< Comprimento exacto de um NIF */
#define MAX_PRODUTOS 10000 /**< Número máximo de produtos em cada instante */

/** Struct da tabela de IVA com letra e percentagem */
typedef struct {
  char classe; /**< Letra identificadora da categoria (ex: 'A', 'B') */
  int taxa;    /**< Percentagem de IVA (ex: 0, 6, 23) */
} Iva;

/**
 *  Produto registado no catalogo do sistema
 */

typedef struct {
  char ean[MAX_EAN]; /**< Codigo de barras EAN-8 ou EAN-13 */
  char iva;          /**< Letra da categoria de IVA aplicavel */
  double preco;      /**< Preco unitario sem IVA */
  int stock;         /**< Quantidade disponivel para venda */
  int vendidos;      /**<  Quantidade que ja foi faturada */
  int no_cesto;      /**< Quantidade que esta atualmente no cesto de compras */
  char descricao[MAX_DESC]; /**<  Nome do produto */
} Produto;

/**
 * Fatura emitida e guardada no historico
 */
typedef struct {
  int id;             /**<ID desta fatura */
  char nif[10];       /**<O NIF com 9 digitos mais o terminador nulo */
  char *nome;         /**< Nome do cliente alocado dinamicamente */
  int num_produtos;   /**< Total de unidades compradas */
  double valor_total; /**< Valor total pago com IVA */
} Fatura;

/**
 * Estado global do programa com catalogo, faturas e tabela de IVA
 */

typedef struct {
  Produto *catalogo;          /**< Array dinamico de produtos */
  int total_produtos;         /**< Numero de produtos no catalogo */
  int capacidade_catalogo;    /**< Capacidade actual do array de produtos */
  Iva tabela_iva[26];         /**< Tabela de IVA indexada por letra */
  Fatura *historico_faturas;  /**< Array dinamico de faturas emitidas */
  int capacidade_faturas;     /**< Capacidade actual do array de faturas */
  int total_faturas;          /**< Faturas existentes no momento */
  int total_faturas_emitidas; /**< Total historico de faturas */
  int total_items_vendidos; /**<Total de items vendidos (decresce ao apagar) */
  int proximo_id_fatura;    /**<ID que vai ser dado á proxima fatura*/
  double total_montante;    /**<Soma do valor de todas as faturas atuais */
} Sistema;

/* --- PROTOTIPOS DAS FUNCOES AUXILIARES --- */
double arredonda(double x);
int e_nif_valido(const char *str);
int e_so_digitos(const char *str);
void extrai_nome(const char *src, char *dest);
int valida_ean(char ean[]);
int obtem_taxa_iva(char classe, Sistema *s);
int match_pattern(const char *texto, const char *padrao);
int procura_produto(Sistema *s, const char *ean);
void garante_espaco_catalogo(Sistema *s);
void garante_espaco_faturas(Sistema *s);
double calcula_preco_com_iva(Sistema *s, int idx);
void imprime_cesto_produto(Sistema *s, int idx);
void imprime_produto_listagem(Sistema *s, int i);
int valida_nome(const char *nome);
int le_descricao(char *desc);
int valida_input_p(char *ean, char iva, double preco, int qtd, char *desc,
                   Sistema *s);
int lista_produtos_padrao(Sistema *s, const char *padrao);
void lista_cesto(Sistema *s);
void altera_cesto(Sistema *s, char *arg1, char *arg2);
void interpreta_cliente(const char *linha, char *nif_buffer, char *nome_buffer);
double processa_cesto(Sistema *s, int *num_produtos);
void remove_stock(Sistema *s, char *ean, char *arg2);
void apaga_fatura(Sistema *s, char *arg1);
void lista_faturas_cliente(Sistema *s, const char *linha, int inicio);
void lista_faturas_todas(Sistema *s);
void ignora_linha();
void inicializa_sistema(Sistema *s);
void carrega_iva(Sistema *s, int argc, char *argv[]);
void liberta_sistema(Sistema *s);

/* --- PROTOTIPOS DOS COMANDOS PRINCIPAIS --- */
void comando_p(Sistema *s);
void comando_l(Sistema *s);
void comando_a(Sistema *s);
void comando_r(Sistema *s);
void comando_f(Sistema *s);
void comando_d(Sistema *s);
void comando_c(Sistema *s);