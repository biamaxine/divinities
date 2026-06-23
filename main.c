#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "main.h"

Letter *head = NULL;

// Converte o primeiro caractere para maiúsculo
char normalize_letter(char c) {
  return (char)toupper((unsigned char)c);
}

// Converte toda a string para maiúsculas (modifica a string original)
void to_uppercase(char *str) {
  for (int i = 0; str[i] != '\0'; i++)
    str[i] = (char)toupper((unsigned char)str[i]);
}

// =============================================================================
// Busca e criação de letras
// =============================================================================

// Busca a letra. Retorna NULL se não existir.
Letter *find_letter(char c) {
  Letter *current = head;
  char upper = normalize_letter(c);

  while (current != NULL) {
    if (current->letter == upper) return current;
    if (current->letter > upper) break;
    current = current->next;
  }
  return NULL;
}

// Cria e retorna um novo nó de letra, inserindo ordenadamente.
Letter *create_letter(char c) {
  Letter *letter = (Letter *)malloc(sizeof(Letter));
  if (letter == NULL) {
    fprintf(stderr, "Erro de alocação de memória.\n");
    exit(1);
  }

  letter->letter = c;
  letter->divinities = 0;
  letter->divinity = NULL;
  letter->next = NULL;
  letter->prev = NULL;

  // Inserção ordenada na lista duplamente encadeada
  if (head == NULL || head->letter > c) {
    letter->next = head;
    if (head != NULL) head->prev = letter;
    head = letter;
  } else {
    Letter *current = head;
    while (current->next != NULL && current->next->letter < c)
      current = current->next;

    letter->next = current->next;
    if (current->next != NULL) current->next->prev = letter;
    current->next = letter;
    letter->prev = current;
  }
  return letter;
}

// =============================================================================
// Manipulação de divindades na lista da letra
// =============================================================================

// Insere uma divindade de forma ordenada na lista da letra.
void insert_divinity_into_letter(Letter *letter, Divinity *new_div) {
  Divinity *current = letter->divinity;
  Divinity *prev = NULL;

  while (current != NULL && strcmp(current->name, new_div->name) < 0) {
    prev = current;
    current = current->next;
  }

  if (prev == NULL) {
    new_div->next = letter->divinity;
    letter->divinity = new_div;
  } else {
    prev->next = new_div;
    new_div->next = current;
  }
  letter->divinities++;
}

// Busca uma divindade pelo nome (exato e em maiúsculas).
// Retorna NULL se não encontrada; caso contrário preenche out_letter e out_prev.
Divinity *find_divinity(const char *name, Letter **out_letter, Divinity **out_prev) {
  if (name == NULL || strlen(name) == 0) return NULL;

  char first = normalize_letter(name[0]);
  Letter *l = find_letter(first);
  if (l == NULL) return NULL;

  Divinity *curr = l->divinity;
  Divinity *prev = NULL;

  while (curr != NULL) {
    if (strcmp(curr->name, name) == 0) {
      *out_letter = l;
      *out_prev = prev;
      return curr;
    }
    prev = curr;
    curr = curr->next;
  }
  return NULL;
}

// =============================================================================
// Remoção e liberação
// =============================================================================

// Desliga uma divindade da lista da letra (sem liberar memória).
// Remove a letra se ela ficar vazia.
void detach_divinity(Letter *letter, Divinity *div, Divinity *prev) {
  if (prev == NULL)
    letter->divinity = div->next;
  else
    prev->next = div->next;

  div->next = NULL;
  letter->divinities--;

  // Se a letra ficou sem divindades, remove o nó da letra.
  if (letter->divinities == 0) {
    if (letter->prev != NULL)
      letter->prev->next = letter->next;
    else
      head = letter->next;
    if (letter->next != NULL) letter->next->prev = letter->prev;
    free(letter);
  }
}

// Remove definitivamente uma divindade (libera memória).
void remove_divinity(Divinity *div, Letter *letter, Divinity *prev) {
  detach_divinity(letter, div, prev);
  free(div->name);
  free(div->pantheon);
  free(div->description);
  free(div);
}

// Libera toda a memória alocada pela estrutura.
void free_all() {
  Letter *l = head;
  while (l != NULL) {
    Letter *next_l = l->next;
    Divinity *d = l->divinity;
    while (d != NULL) {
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

// =============================================================================
// Entrada de dados do usuário
// =============================================================================

// Lê uma string do teclado com suporte a espaços.
// Remove o newline final e retorna uma string alocada dinamicamente.
char *read_string(const char *prompt) {
  printf("%s", prompt);
  char buffer[256];
  if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
    char *empty = malloc(1);
    empty[0] = '\0';
    return empty;
  }
  size_t len = strlen(buffer);
  if (len > 0 && buffer[len - 1] == '\n') buffer[len - 1] = '\0';
  char *str = malloc(strlen(buffer) + 1);
  if (str == NULL) {
    fprintf(stderr, "Erro de alocação.\n");
    exit(1);
  }
  strcpy(str, buffer);
  return str;
}

// =============================================================================
// Persistência (arquivo divinities.txt)
// =============================================================================

// Adiciona uma divindade a partir de strings já prontas.
// Assume que o nome não existe e que as strings já estão em maiúsculas.
void add_divinity_from_strings(char *name, char *pantheon, char *description) {
  Divinity *new_div = (Divinity *)malloc(sizeof(Divinity));
  if (new_div == NULL) {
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

  char first = normalize_letter(name[0]);
  Letter *letter = find_letter(first);
  if (letter == NULL) letter = create_letter(first);
  insert_divinity_into_letter(letter, new_div);
}

// Salva todas as divindades no arquivo "divinities.txt".
void save_all() {
  FILE *fp = fopen("divinities.txt", "w");
  if (fp == NULL) {
    fprintf(stderr, "Erro ao abrir arquivo para escrita.\n");
    return;
  }

  Letter *letter = head;
  while (letter != NULL) {
    Divinity *d = letter->divinity;
    while (d != NULL) {
      fprintf(fp, "%s|%s|%s\n", d->name, d->pantheon, d->description);
      d = d->next;
    }
    letter = letter->next;
  }
  fclose(fp);
}

// Carrega divindades do arquivo "divinities.txt" (se existir).
void load_all() {
  FILE *fp = fopen("divinities.txt", "r");
  if (fp == NULL) return;   // Arquivo ainda não existe

  char line[512];
  while (fgets(line, sizeof(line), fp) != NULL) {
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
    if (strlen(line) == 0) continue;

    // Extrai campos separados por '|'
    char *first_sep = strchr(line, '|');
    if (first_sep == NULL) continue;
    char *second_sep = strchr(first_sep + 1, '|');
    if (second_sep == NULL) continue;

    *first_sep = '\0';
    *second_sep = '\0';
    char *name = line;
    char *pantheon = first_sep + 1;
    char *description = second_sep + 1;

    // Aloca cópias
    char *name_copy = strdup(name);
    char *pantheon_copy = strdup(pantheon);
    char *desc_copy = strdup(description);
    if (name_copy == NULL || pantheon_copy == NULL || desc_copy == NULL) {
      fprintf(stderr, "Erro de alocação ao carregar divindade.\n");
      free(name_copy);
      free(pantheon_copy);
      free(desc_copy);
      fclose(fp);
      free_all();
      exit(1);
    }

    // Ignora duplicatas
    Letter *dummy_letter;
    Divinity *dummy_prev;
    if (find_divinity(name_copy, &dummy_letter, &dummy_prev) != NULL) {
      free(name_copy);
      free(pantheon_copy);
      free(desc_copy);
      continue;
    }

    add_divinity_from_strings(name_copy, pantheon_copy, desc_copy);
  }
  fclose(fp);
}

// =============================================================================
// Funções do CRUD
// =============================================================================

void divinity_register_process() {
  printf("\n================================= CADASTRAR DIVINDADE =================================\n");

  char *name = read_string("Nome: ");
  if (strlen(name) == 0) {
    printf("Nome não pode ser vazio.\n");
    free(name);
    return;
  }
  to_uppercase(name);

  Letter *dummy_letter;
  Divinity *dummy_prev;
  if (find_divinity(name, &dummy_letter, &dummy_prev) != NULL) {
    printf("Divindade '%s' já existe.\n", name);
    free(name);
    return;
  }

  char *pantheon = read_string("Panteão: ");
  to_uppercase(pantheon);
  char *description = read_string("Descrição: ");
  to_uppercase(description);

  add_divinity_from_strings(name, pantheon, description);
  printf("Divindade '%s' cadastrada com sucesso!\n", name);
}

void divinity_list_process() {
  Letter *letter = head;
  while (letter != NULL) {
    printf("\n--- %c ---\n", letter->letter);
    Divinity *current_div = letter->divinity;
    int index = 1;
    while (current_div != NULL) {
      printf("%d. %s\n", index, current_div->name);
      index++;
      current_div = current_div->next;
    }
    letter = letter->next;
  }
}

void divinity_search_process() {
  printf("\n================================= BUSCAR DIVINDADE =================================\n");
  char *name = read_string("Nome: ");
  if (strlen(name) == 0) {
    printf("Nome não pode ser vazio.\n");
    free(name);
    return;
  }
  to_uppercase(name);

  Letter *letter;
  Divinity *prev;
  Divinity *div = find_divinity(name, &letter, &prev);
  if (div == NULL) {
    printf("Divindade '%s' não encontrada.\n", name);
    free(name);
    return;
  }

  printf("\nNome: %s\n", div->name);
  printf("Panteão: %s\n", div->pantheon);
  printf("Descrição: %s\n", div->description);
  free(name);
}

void divinity_update_process() {
  printf("\n================================= ATUALIZAR DIVINDADE =================================\n");
  char *name = read_string("Nome da divindade a atualizar: ");
  if (strlen(name) == 0) {
    printf("Nome inválido.\n");
    free(name);
    return;
  }
  to_uppercase(name);

  Letter *letter;
  Divinity *prev;
  Divinity *div = find_divinity(name, &letter, &prev);
  if (div == NULL) {
    printf("Divindade '%s' não encontrada.\n", name);
    free(name);
    return;
  }
  free(name);

  printf("Deixe em branco para manter o valor atual.\n");
  char *new_name = read_string("Novo nome: ");
  int name_changed = 0;

  if (strlen(new_name) > 0) {
    to_uppercase(new_name);
    if (strcmp(new_name, div->name) != 0) {
      Letter *temp_letter;
      Divinity *temp_prev;
      if (find_divinity(new_name, &temp_letter, &temp_prev) != NULL) {
        printf("Já existe uma divindade com o nome '%s'. Nome não foi alterado.\n", new_name);
        free(new_name);
      } else {
        name_changed = 1;
      }
    } else {
      free(new_name);
    }
  } else {
    free(new_name);
  }

  char *new_pantheon = read_string("Novo panteão: ");
  char *new_description = read_string("Nova descrição: ");

  if (strlen(new_pantheon) > 0) {
    to_uppercase(new_pantheon);
    free(div->pantheon);
    div->pantheon = new_pantheon;
  } else {
    free(new_pantheon);
  }

  if (strlen(new_description) > 0) {
    to_uppercase(new_description);
    free(div->description);
    div->description = new_description;
  } else {
    free(new_description);
  }

  // Se o nome foi alterado, reposiciona a divindade na estrutura
  if (name_changed) {
    detach_divinity(letter, div, prev);

    free(div->name);
    div->name = new_name;   // new_name já alocada e em maiúsculas

    char first_char = normalize_letter(div->name[0]);
    Letter *new_letter = find_letter(first_char);
    if (new_letter == NULL) new_letter = create_letter(first_char);
    insert_divinity_into_letter(new_letter, div);
  }

  printf("Divindade '%s' atualizada com sucesso.\n", div->name);
}

void divinity_delete_process() {
  printf("\n================================= OBLITERAR DIVINDADE =================================\n");
  char *name = read_string("Nome da divindade a obliterar: ");
  if (strlen(name) == 0) {
    printf("Nome inválido.\n");
    free(name);
    return;
  }
  to_uppercase(name);

  Letter *letter;
  Divinity *prev;
  Divinity *div = find_divinity(name, &letter, &prev);
  if (div == NULL) {
    printf("Divindade '%s' não encontrada.\n", name);
    free(name);
    return;
  }
  free(name);

  remove_divinity(div, letter, prev);
  printf("Divindade obliterada com sucesso.\n");
}

// =============================================================================
// Programa principal
// =============================================================================
int main() {
  load_all();

  int opcao;
  do {
    printf("\n===================== DIVINDADES =====================\n");
    printf("Escolha uma opção:\n");
    printf("1. Cadastrar Divindade;\n");
    printf("2. Listar Divindades;\n");
    printf("3. Buscar Divindade;\n");
    printf("4. Atualizar Divindade;\n");
    printf("5. Obliterar Divindade;\n");
    printf("6. Sair;\n");
    printf("Opção: ");

    if (scanf("%d", &opcao) != 1) {
      printf("Entrada inválida. Tente novamente.\n");
      int c;
      while ((c = getchar()) != '\n' && c != EOF);
      continue;
    }
    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    switch (opcao) {
      case 1: divinity_register_process(); break;
      case 2: divinity_list_process(); break;
      case 3: divinity_search_process(); break;
      case 4: divinity_update_process(); break;
      case 5: divinity_delete_process(); break;
      case 6: printf("Encerrando...\n"); break;
      default: printf("Opção inválida.\n");
    }
  } while (opcao != 6);

  save_all();
  free_all();
  return 0;
}
