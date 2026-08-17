/*
 * RESUME
 *
 * resume.c - Dump y Resume de sesiones de escaneo
 *
 */

#define _GNU_SOURCE
#include "dirb.h"


/*
 * DUMP_PATHS: Genera las rutas de los ficheros de volcado
 *
 */

static void dump_paths(char **dumppath, char **optionspath, char **wordlistpath, char **dirlistpath) {
  char *home;

  home = getenv("HOME");

  asprintf(dumppath, "%s/%s", home, DUMP_DIR);
  asprintf(optionspath, "%s/%s", home, OPTIONS_DUMP);
  asprintf(wordlistpath, "%s/%s", home, WORDLIST_DUMP);
  asprintf(dirlistpath, "%s/%s", home, DIRLIST_DUMP);

}


/*
 * DUMP_WORDS: Vuelca a fichero una lista de palabras
 *
 */

static void dump_words(const char *file, struct words *base, const char *label) {
  FILE *dumpfile;
  struct words *current=base;

  unlink(file);
  dumpfile=abrir_file((char *)file);

  while(current->siguiente!=0) {
    if(options.debuging>6) printf("[++++++] dump() %s: %s\n", label, current->word);
    fwrite(current->word, strlen(current->word), 1, dumpfile);
    fwrite("\n", 1, 1, dumpfile);
    current=current->siguiente;
    }

  fclose(dumpfile);

}


/*
 * RESTORE_LIST: Recupera una lista de palabras volcada a fichero
 *
 */

static struct words *restore_list(char *file, struct words **final) {
  struct words *base;

  base=crea_wordlist_fich(file);
  *final=words_tail(base);

  return base;

}


/*
 * DUMP: Vuelca a fichero el estado de una sesion de escaneo
 *
 */

void dump(void) {
  FILE *dumpfile;
  struct stat buffer;
  struct tm *ptr;
  time_t tm;
  char *dumppath=NULL;
  char *optionspath=NULL;
  char *wordlistpath=NULL;
  char *dirlistpath=NULL;

  tm = time(NULL);
  ptr = localtime(&tm);

  if(options.debuging>2) printf("[++] dump() Dumping Session State AT %s", asctime(ptr)); fflush(stdout);


  // Comprobamos si existe el directorio y sino intentamos crealo

  dump_paths(&dumppath, &optionspath, &wordlistpath, &dirlistpath);

  if(stat(dumppath, &buffer)<0) {
    if(mkpath(dumppath, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH)<0) {
      fatal("\n(!) FATAL: Error creating resume directory: %s\n", DUMP_DIR);
      }
    }


  // Volcamos la estructura options

  unlink(optionspath);
  dumpfile=abrir_file(optionspath);
  fwrite(&options, sizeof(struct opciones), 1, dumpfile);
  fclose(dumpfile);


  // Volcamos la wordlist

  dump_words(wordlistpath, wordlist_base, "WORD");


  // Volvamos la dirlist

  dump_words(dirlistpath, dirlist_current, "DIR");


}


/*
 * RESUME: Restaura el estado de una sesion de escaneo
 *
 */

void resume(void) {
  FILE *desc;
  char *dumppath=NULL;
  char *optionspath=NULL;
  char *wordlistpath=NULL;
  char *dirlistpath=NULL;

  resuming=1;

  dump_paths(&dumppath, &optionspath, &wordlistpath, &dirlistpath);

  // Recuperamos la estructura options

  desc=open_file(optionspath, "r", "input file");
  fread(&options, sizeof(struct opciones), 1, desc);
  fclose(desc);


  // Inicializamos

  check_url(options.current_dir);
  get_options();
  init_exts();
  IMPRIME("CURRENT_BASE: %s\n", options.current_dir);
  IMPRIME("CURRENT_WORD: %s\n", options.current_word);
  IMPRIME("\n-----------------\n\n");


  // Mutations

  /*
  if(options.mutations_file) {
    muts_base=crea_wordlist_fich(options.mutation_file);
    } else if(options.mutations_list) {
    muts_base=crea_extslist(options.mutation_list);
    }
  */

  // Recuperamos la dirlist

  dirlist_base=restore_list(dirlistpath, &dirlist_final);
  dirlist_current=dirlist_base;


  // Recuperamos la wordlist

  wordlist_base=restore_list(wordlistpath, &wordlist_final);
  wordlist_current=wordlist_base;
  while(wordlist_current->siguiente!=0 && strncmp(wordlist_current->word, options.current_word, STRING_SIZE-1)!=0) { wordlist_current=wordlist_current->siguiente; }
  
  // Avanzamos la wordlist en 1
  wordlist_current=wordlist_current->siguiente;


  // Relanzamos el scan

  lanza_ataque(options.current_dir, wordlist_current);


  // Finalizamos

  cierre();
  exit(0);

}


/*
 * MKPATH: Crea el el directorio de volcado recursivamente (pcatalina)
 *
 */

int mkpath(const char *s, mode_t mode){
  char *q, *r = NULL, *path = NULL, *up = NULL;
  int rv;

  rv = -1;

  if(strcmp(s, ".") == 0 || strcmp(s, "/") == 0) return(0);

  if((path = strdup(s)) == NULL) return(-1);

  if((q = strdup(s)) == NULL) return(-1);

  if((r = dirname(q)) == NULL) goto out;

  if((up = strdup(r)) == NULL) return(-1);

  if((mkpath(up, mode) == -1) && (errno != EEXIST)) goto out;

  if((mkdir(path, mode) == -1) && (errno != EEXIST)) rv = -1;
    else rv = 0;

out:
  if(up != NULL) free(up);
  free(q);
  free(path);
  return(rv);

}

