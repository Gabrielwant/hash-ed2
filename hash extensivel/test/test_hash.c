#include <stdio.h>
#include "../include/hash.h"

int main()
{
  Hash *h = criarHash("dados.bin");

  printf("Inserindo...\n");
  inserir(h, 10, 100);
  inserir(h, 20, 200);
  inserir(h, 30, 300);
  inserir(h, 40, 400);
  inserir(h, 50, 500);

  int valor;

  printf("Buscando...\n");
  if (buscar(h, 30, &valor))
    printf("Chave 30 -> %d\n", valor);
  else
    printf("Nao encontrou\n");

  printf("Removendo...\n");
  remover(h, 30);

  if (buscar(h, 30, &valor))
    printf("Erro: ainda existe\n");
  else
    printf("Remocao OK\n");

  fecharHash(h);
  return 0;
}