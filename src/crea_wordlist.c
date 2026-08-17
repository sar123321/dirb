/*
 * DIRB
 *
 * crea_wordlist.c - Crea la lista de palabras a probar
 *
 */

#include <stdio.h>
#include "dirb.h"


/*
 * CREA_WORDLIST: Crea la lista de palabras a probar a partir de un fichero
 *
 */

struct words *crea_wordlist(char *ficheros) {
  struct words *current;
  char current_file[STRING_SIZE];


  // Inicializamos

  current=words_new();
  wordlist_base=current;
  contador=0;

  if(!options.silent_mode) printf("*** Generating Wordlist...\r");
  fflush(stdout);


  // Bucle de generacion de wordlist

  while(next_token(&ficheros, current_file)) {

    current=words_from_file(current_file, "wordlist file", current, 1, &contador);

    }


  // Operaciones finales

  wordlist_final=current;

  elimina_dupwords(wordlist_base);

  clear_line();
  IMPRIME("GENERATED WORDS: %d\n", contador);

  if(contador>BIGWORDLIST) {
    IMPRIME("(!) WARNING: Wordlist is too large. This will take a long time to end.\n");
    IMPRIME("    (Use mode '-w' if you want to scan anyway)\n");
    if(options.exitonwarn) exit(-3);
    }

  return wordlist_base;

}


/*
 * crea_wordlist_fich: Crea una lista de palabras a partir de un fichero
 *
 */

struct words *crea_wordlist_fich(char *fichero) {
  struct words *ebase;


  // Inicializamos

  ebase=words_new();


  // Abrimos el fichero y creamos su lista

  words_from_file(fichero, "words file", ebase, 0, 0);

  elimina_dupwords(ebase);

  words_debug(5, "crea_wordlist_fich", "WORD", ebase);

  return ebase;

}



/*
 * CREA_EXTSLIST: Crea la lista de extensiones
 *
 */

struct words *crea_extslist(char *lista) {
  char cbuffer[STRING_SIZE];
  struct words *ecurrent;
  struct words *ebase;


  // Inicializamos

  ecurrent=words_new();
  ebase=ecurrent;


  while(next_token(&lista, cbuffer)) {

    // Metemos en la lista

    ecurrent=words_add(ecurrent, cbuffer);

    }

  elimina_dupwords(ebase);

  words_debug(5, "crea_extslist", "EXT", ebase);

  return ebase;

}

/*
 * COUNT_WORDS: Cuenta las palabras de una wordlist
 *
 */

int count_words(struct words *list) {
  int count=0;
  struct words *ptr;

  ptr=list;

  while(ptr->siguiente!=0) {
	count++;
	ptr=ptr->siguiente;
	}

  return count;

}

