#include <stdio.h>
#include <stdlib.h>
#include "../include/hash.h"

int funcaoHash(int chave, int profundidade)
{
  return chave & ((1 << profundidade) - 1);
}

Hash *criarHash(char *nome)
{
  Hash *h = (Hash *)malloc(sizeof(Hash));
  if (!h)
  {
    fprintf(stderr, "Erro: falha ao alocar Hash.\n");
    return NULL;
  }

  h->arquivo = fopen(nome, "wb+");
  if (!h->arquivo)
  {
    fprintf(stderr, "Erro: nao foi possivel abrir o arquivo '%s'.\n", nome);
    free(h);
    return NULL;
  }

  h->profundidadeGlobal = 1;
  h->tamanhoDir = 2;

  h->diretorio = (long *)malloc(sizeof(long) * 2);
  if (!h->diretorio)
  {
    fprintf(stderr, "Erro: falha ao alocar diretorio.\n");
    fclose(h->arquivo);
    free(h);
    return NULL;
  }

  Bucket b;
  b.profundidadeLocal = 1;
  b.qtd = 0;

  fseek(h->arquivo, 0, SEEK_SET);
  fwrite(&b, sizeof(Bucket), 1, h->arquivo);
  fwrite(&b, sizeof(Bucket), 1, h->arquivo);

  h->diretorio[0] = 0;
  h->diretorio[1] = sizeof(Bucket);

  return h;
}

void fecharHash(Hash *h)
{
  if (!h)
    return;
  if (h->arquivo)
    fclose(h->arquivo);
  free(h->diretorio);
  free(h);
}

int inserir(Hash *h, int chave, int valor)
{
  int idx = funcaoHash(chave, h->profundidadeGlobal);
  long pos = h->diretorio[idx];

  Bucket b;
  fseek(h->arquivo, pos, SEEK_SET);
  fread(&b, sizeof(Bucket), 1, h->arquivo);

  /* Se a chave já existe, apenas atualiza o valor.
     Isso evita loop infinito quando o bucket está cheio de chaves iguais. */
  for (int i = 0; i < b.qtd; i++)
  {
    if (b.registros[i].chave == chave)
    {
      b.registros[i].valor = valor;
      fseek(h->arquivo, pos, SEEK_SET);
      fwrite(&b, sizeof(Bucket), 1, h->arquivo);
      return 1;
    }
  }

  /* Há espaço no bucket → insere normalmente */
  if (b.qtd < TAM_BUCKET)
  {
    b.registros[b.qtd].chave = chave;
    b.registros[b.qtd].valor = valor;
    b.qtd++;

    fseek(h->arquivo, pos, SEEK_SET);
    fwrite(&b, sizeof(Bucket), 1, h->arquivo);
    return 1;
  }

  /* Bucket cheio → divide e tenta de novo */
  if (!dividirBucket(h, idx))
  {
    fprintf(stderr, "Erro: nao foi possivel inserir chave %d.\n", chave);
    return 0;
  }

  return inserir(h, chave, valor);
}

int buscar(Hash *h, int chave, int *valor)
{
  int idx = funcaoHash(chave, h->profundidadeGlobal);
  long pos = h->diretorio[idx];

  Bucket b;
  fseek(h->arquivo, pos, SEEK_SET);
  fread(&b, sizeof(Bucket), 1, h->arquivo);

  for (int i = 0; i < b.qtd; i++)
  {
    if (b.registros[i].chave == chave)
    {
      *valor = b.registros[i].valor;
      return 1;
    }
  }
  return 0;
}

int remover(Hash *h, int chave)
{
  int idx = funcaoHash(chave, h->profundidadeGlobal);
  long pos = h->diretorio[idx];

  Bucket b;
  fseek(h->arquivo, pos, SEEK_SET);
  fread(&b, sizeof(Bucket), 1, h->arquivo);

  for (int i = 0; i < b.qtd; i++)
  {
    if (b.registros[i].chave == chave)
    {
      b.registros[i] = b.registros[b.qtd - 1];
      b.qtd--;

      fseek(h->arquivo, pos, SEEK_SET);
      fwrite(&b, sizeof(Bucket), 1, h->arquivo);
      return 1;
    }
  }
  return 0;
}

void dobrarDiretorio(Hash *h)
{
  int novoTam = h->tamanhoDir * 2;
  long *novoDir = (long *)malloc(sizeof(long) * novoTam);
  if (!novoDir)
  {
    fprintf(stderr, "Erro: falha ao alocar novo diretorio.\n");
    return;
  }

  for (int i = 0; i < h->tamanhoDir; i++)
  {
    novoDir[i] = h->diretorio[i];
    novoDir[i + h->tamanhoDir] = h->diretorio[i];
  }

  free(h->diretorio);
  h->diretorio = novoDir;
  h->tamanhoDir = novoTam;
  h->profundidadeGlobal++;
}

int dividirBucket(Hash *h, int indice)
{
  long pos = h->diretorio[indice];

  /* 1. Lê o bucket e salva os registros ANTES de qualquer modificação.
        No código original, os registros eram copiados depois de zerar o bucket,
        perdendo os dados durante a redistribuição. */
  Bucket velho;
  fseek(h->arquivo, pos, SEEK_SET);
  fread(&velho, sizeof(Bucket), 1, h->arquivo);

  int antigaProf = velho.profundidadeLocal;
  int qtdSalva = velho.qtd;

  Registro temp[TAM_BUCKET];
  for (int i = 0; i < qtdSalva; i++)
    temp[i] = velho.registros[i];

  /* 2. Dobra o diretório se a profundidade local atingiu a global. */
  if (antigaProf == h->profundidadeGlobal)
    dobrarDiretorio(h);

  /* 3. Aloca o novo bucket no final do arquivo. */
  Bucket novo;
  novo.profundidadeLocal = antigaProf + 1;
  novo.qtd = 0;

  fseek(h->arquivo, 0, SEEK_END);
  long novaPos = ftell(h->arquivo);
  fwrite(&novo, sizeof(Bucket), 1, h->arquivo);

  /* 4. Reescreve o bucket original zerado com profundidade incrementada. */
  velho.profundidadeLocal = antigaProf + 1;
  velho.qtd = 0;
  fseek(h->arquivo, pos, SEEK_SET);
  fwrite(&velho, sizeof(Bucket), 1, h->arquivo);

  /* 5. Redireciona entradas do diretório:
        - Entradas que apontam para 'pos' com bit 'antigaProf' = 1 → novo bucket
        - Demais permanecem no bucket original
        O índice é recalculado com a profundidade global atual (já dobrada),
        garantindo que o redirecionamento seja correto. */
  for (int i = 0; i < h->tamanhoDir; i++)
  {
    if (h->diretorio[i] == pos)
    {
      if ((i >> antigaProf) & 1)
        h->diretorio[i] = novaPos;
    }
  }

  /* 6. Reinsere os registros salvos. Agora cada chave será roteada corretamente
        pelo diretório já atualizado. */
  for (int i = 0; i < qtdSalva; i++)
    inserir(h, temp[i].chave, temp[i].valor);

  return 1;
}