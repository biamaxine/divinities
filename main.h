#ifndef MAIN_H
#define MAIN_H

// Estrutura para uma divindade
typedef struct Divinity
{
  char *name;            // Nome da divindade
  char *pantheon;        // Panteão da divindade
  char *description;     // Descrição da divindade
  struct Divinity *next; // Próxima divindade na mesma letra
} Divinity;

// Estrutura para uma letra
typedef struct Letter
{
  char letter;         // Letra (maiúscula)
  int divinities;      // Quantidade de divindades cadastradas com esta letra
  Divinity *divinity;  // Primeira divindade da lista
  struct Letter *next; // Próxima letra
  struct Letter *prev; // Letra anterior
} Letter;

#endif
