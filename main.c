#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "main.h"

Letter *head = NULL;

/* =========================== Funções auxiliares =========================== */

// Converte o primeiro caractere para maiúsculo
char normalize_letter(char c)
{
  return (char)toupper((unsigned char)c);
}

// Busca a letra. Retorna NULL se não existir.
Letter *find_letter(char c)
{
  Letter *current = head;

  char upper = normalize_letter(c);

  while (current != NULL)
  {
    if (current->letter == upper)
      return current;

    if (current->letter > upper)
      break;

    current = current->next;
  }
  return NULL;
}

// Cria e retorna um novo nó de letra.
Letter *create_letter(char c)
{
  Letter *letter = (Letter *)malloc(sizeof(Letter));

  if (letter == NULL)
  {
    fprintf(stderr, "Erro de alocação de memória.\n");
    exit(1);
  }

  letter->letter = c;
  letter->divinities = 0;
  letter->divinity = NULL;
  letter->next = NULL;
  letter->prev = NULL;

  // Inserindo ordenadamente.
  if (head == NULL || head->letter > c)
  {
    letter->next = head;

    if (head != NULL)
      head->prev = letter;

    head = letter;
  }
  else
  {
    Letter *current = head;

    while (current->next != NULL && current->next->letter < c)
      current = current->next;

    letter->next = current->next;

    if (current->next != NULL)
      current->next->prev = letter;

    current->next = letter;
    letter->prev = current;
  }
  return letter;
}

// Insere uma divindade.
void insert_divinity_into_letter(Letter *letter, Divinity *new_div)
{
  Divinity *current = letter->divinity;
  Divinity *prev = NULL;

  while (current != NULL && strcmp(current->name, new_div->name) < 0)
  {
    prev = current;
    current = current->next;
  }

  if (prev == NULL)
  {
    new_div->next = letter->divinity;
    letter->divinity = new_div;
  }
  else
  {
    prev->next = new_div;
    new_div->next = current;
  }

  letter->divinities++;
}

// Busca uma divindade.
Divinity *find_divinity(const char *name, Letter **out_letter, Divinity **out_prev)
{
  if (name == NULL || strlen(name) == 0)
    return NULL;

  char first = normalize_letter(name[0]);
  Letter *l = find_letter(first);

  if (l == NULL)
    return NULL;

  Divinity *curr = l->divinity;
  Divinity *prev = NULL;

  while (curr != NULL)
  {
    if (strcmp(curr->name, name) == 0)
    {
      *out_letter = l;
      *out_prev = prev;
      return curr;
    }

    prev = curr;
    curr = curr->next;
  }

  return NULL;
}

// Remove uma divindade.
void remove_divinity(Divinity *div, Letter *letter, Divinity *prev)
{
  // Desliga da lista simples
  if (prev == NULL)
  {
    letter->divinity = div->next;
  }
  else
  {
    prev->next = div->next;
  }

  // Libera os campos alocados.
  free(div->name);
  free(div->pantheon);
  free(div->description);
  free(div);

  letter->divinities--;

  // Se a letra ficou sem divindades, remove o nó da letra.
  if (letter->divinities == 0)
  {
    if (letter->prev != NULL)
      letter->prev->next = letter->next;
    else
      head = letter->next;

    if (letter->next != NULL)
      letter->next->prev = letter->prev;

    free(letter);
  }
}

// Libera toda a memória alocada.
void free_all()
{
  Letter *l = head;

  while (l != NULL)
  {
    Letter *next_l = l->next;
    Divinity *d = l->divinity;

    while (d != NULL)
    {
      Divinity *next_d = d->next;
      free(d->name);
      free(d->pantheon);
      free(d->description);
      free(d);
      d = next_d;
    }

    free(l);
    l = next_l;
  }

  head = NULL;
}

// Lê uma string do teclado com suporte a espaços. Remove o newline final.
char *read_string(const char *prompt)
{
  printf("%s", prompt);
  char buffer[256];
  if (fgets(buffer, sizeof(buffer), stdin) == NULL)
  {
    // Em caso de erro, retorna string vazia
    char *empty = malloc(1);
    empty[0] = '\0';
    return empty;
  }
  size_t len = strlen(buffer);
  if (len > 0 && buffer[len - 1] == '\n')
    buffer[len - 1] = '\0';
  char *str = malloc(strlen(buffer) + 1);
  if (str == NULL)
  {
    fprintf(stderr, "Erro de alocação.\n");
    exit(1);
  }
  strcpy(str, buffer);
  return str;
}

/* =========================== Funções do CRUD =========================== */

void divinity_register_process()
{
  printf("\n================================= CADASTRAR DIVINDADE =================================\n");

  char *name = read_string("Nome: ");
  if (strlen(name) == 0)
  {
    printf("Nome não pode ser vazio.\n");
    free(name);
    return;
  }

  // Verifica se já existe
  Letter *dummy_letter;
  Divinity *dummy_prev;
  if (find_divinity(name, &dummy_letter, &dummy_prev) != NULL)
  {
    printf("Divindade '%s' já existe.\n", name);
    free(name);
    return;
  }

  char *pantheon = read_string("Panteão: ");
  char *description = read_string("Descrição: ");

  // Cria a nova divindade
  Divinity *new_div = (Divinity *)malloc(sizeof(Divinity));
  if (new_div == NULL)
  {
    fprintf(stderr, "Erro de alocação.\n");
    free(name);
    free(pantheon);
    free(description);
    exit(1);
  }

  new_div->name = name;
  new_div->pantheon = pantheon;
  new_div->description = description;
  new_div->next = NULL;

  // Obtém ou cria a letra correspondente
  char first = normalize_letter(name[0]);
  Letter *letter = find_letter(first);
  if (letter == NULL)
  {
    letter = create_letter(first);
  }

  insert_divinity_into_letter(letter, new_div);
  printf("Divindade '%s' cadastrada com sucesso!\n", name);
}

void divinity_search_process()
{
  printf("\n================================= BUSCAR DIVINDADE =================================\n");
  char *name = read_string("Nome: ");
  if (strlen(name) == 0)
  {
    printf("Nome não pode ser vazio.\n");
    free(name);
    return;
  }

  Letter *letter;
  Divinity *prev;
  Divinity *div = find_divinity(name, &letter, &prev);
  if (div == NULL)
  {
    printf("Divindade '%s' não encontrada.\n", name);
    free(name);
    return;
  }

  printf("\nNome: %s\n", div->name);
  printf("Panteão: %s\n", div->pantheon);
  printf("Descrição: %s\n", div->description);
  free(name);
}

void divinity_update_process()
{
  printf("\n================================= ATUALIZAR DIVINDADE =================================\n");
  char *name = read_string("Nome da divindade a atualizar: ");
  if (strlen(name) == 0)
  {
    printf("Nome inválido.\n");
    free(name);
    return;
  }

  Letter *letter;
  Divinity *prev;
  Divinity *div = find_divinity(name, &letter, &prev);
  if (div == NULL)
  {
    printf("Divindade '%s' não encontrada.\n", name);
    free(name);
    return;
  }
  free(name);

  printf("Deixe em branco para manter o valor atual.\n");
  char *new_pantheon = read_string("Novo panteão: ");
  char *new_description = read_string("Nova descrição: ");

  if (strlen(new_pantheon) > 0)
  {
    free(div->pantheon);
    div->pantheon = new_pantheon;
  }
  else
  {
    free(new_pantheon);
  }

  if (strlen(new_description) > 0)
  {
    free(div->description);
    div->description = new_description;
  }
  else
  {
    free(new_description);
  }

  printf("Divindade '%s' atualizada com sucesso.\n", div->name);
}

void divinity_delete_process()
{
  printf("\n================================= OBLITERAR DIVINDADE =================================\n");
  char *name = read_string("Nome da divindade a obliterar: ");
  if (strlen(name) == 0)
  {
    printf("Nome inválido.\n");
    free(name);
    return;
  }

  Letter *letter;
  Divinity *prev;
  Divinity *div = find_divinity(name, &letter, &prev);
  if (div == NULL)
  {
    printf("Divindade '%s' não encontrada.\n", name);
    free(name);
    return;
  }
  free(name);

  remove_divinity(div, letter, prev);
  printf("Divindade obliterada com sucesso.\n");
}

/* =========================== Programa principal =========================== */
int main()
{
  int opcao;
  do
  {
    printf("\n===================== DIVINDADES =====================\n");
    printf("Escolha uma opção:\n");
    printf("1. Cadastrar Divindade;\n");
    printf("2. Buscar Divindade;\n");
    printf("3. Atualizar Divindade;\n");
    printf("4. Obliterar Divindade;\n");
    printf("5. Sair;\n");
    printf("Opção: ");

    if (scanf("%d", &opcao) != 1)
    {
      printf("Entrada inválida. Tente novamente.\n");
      // Limpa o buffer
      int c;
      while ((c = getchar()) != '\n' && c != EOF)
        ;
      continue;
    }
    // Consome o newline deixado pelo scanf
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
      ;

    switch (opcao)
    {
    case 1:
      divinity_register_process();
      break;
    case 2:
      divinity_search_process();
      break;
    case 3:
      divinity_update_process();
      break;
    case 4:
      divinity_delete_process();
      break;
    case 5:
      printf("Encerrando...\n");
      break;
    default:
      printf("Opção inválida.\n");
    }
  } while (opcao != 5);

  free_all();
  return 0;
}
