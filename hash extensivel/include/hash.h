#ifndef HASH_H
#define HASH_H

#include <stdio.h>

#define TAM_BUCKET 4

typedef struct
{
  int chave;
  int valor;
} Registro;

typedef struct
{
  int profundidadeLocal;
  int qtd;
  Registro registros[TAM_BUCKET];
} Bucket;

typedef struct
{
  FILE *arquivo;
  int profundidadeGlobal;
  long *diretorio;
  int tamanhoDir;
} Hash;

/* Cria o arquivo de hash */
Hash *criarHash(char *nome);

/* Fecha e libera memória */
void fecharHash(Hash *h);

/* Insere um registro */
int inserir(Hash *h, int chave, int valor);

/* Busca um registro */
int buscar(Hash *h, int chave, int *valor);

/* Remove um registro */
int remover(Hash *h, int chave);

/* Função hash */
int funcaoHash(int chave, int profundidade);

/* Divide bucket */
int dividirBucket(Hash *h, int indice);

/* Dobra diretório */
void dobrarDiretorio(Hash *h);

#endif