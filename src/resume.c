/*
 * RESUME
 *
 * resume.c - Dump y Resume de sesiones de escaneo
 *
 */

#define _GNU_SOURCE
#include "dirb.h"


/*
 * STATE_PATH: Construye la ruta de un fichero de estado
 *
 */

static char *state_path(const char *home, const char *relativa) {
  char *path=NULL;

  if(asprintf(&path, "%s/%s", home, relativa)<0) {
    fatal("\n(!) FATAL: Out of memory building the resume path: %s\n", relativa);
    }

  return path;

}


/*
 * STATE_HOME: Devuelve el HOME del usuario o 0 si no esta definido
 *
 */

static char *state_home(void) {
  char *home;

  home=getenv("HOME");

  if(home==0 || strlen(home)==0) return 0;

  return home;

}


/*
 * DUMP_OPEN: Abre (truncando) un fichero de estado
 *
 */

static FILE *dump_open(const char *path) {
  FILE *dumpfile;

  if(unlink(path)<0 && errno!=ENOENT) {
    aviso("\n(!) WARNING: Error removing old session state file: %s (%s)\n", path, strerror(errno));
    return 0;
    }

  if((dumpfile=fopen(path, "w"))==0) {
    aviso("\n(!) WARNING: Error opening session state file: %s (%s)\n", path, strerror(errno));
    return 0;
    }

  return dumpfile;

}


/*
 * DUMP_CLOSE: Cierra un fichero de estado comprobando los errores de escritura
 *
 */

static int dump_close(FILE *dumpfile, const char *path) {
  int failed;

  failed=ferror(dumpfile);

  if(fclose(dumpfile)!=0) failed=1;

  if(failed) {
    aviso("\n(!) WARNING: Error writing session state file: %s (%s)\n", path, strerror(errno));
    return -1;
    }

  return 0;

}


/*
 * DUMP: Vuelca a fichero el estado de una sesion de escaneo
 *
 */

void dump(void) {
  FILE *dumpfile;
  struct words *current;
  struct stat buffer;
  struct tm *ptr;
  time_t tm;
  char *home=NULL;
  char *dumppath=NULL;
  char *optionspath=NULL;
  char *wordlistpath=NULL;
  char *dirlistpath=NULL;

  tm = time(NULL);
  ptr = localtime(&tm);

  if(options.debuging>2) printf("[++] dump() Dumping Session State AT %s", ptr!=0 ? asctime(ptr) : "(unknown)\n");
  fflush(stdout);


  // Comprobamos si existe el directorio y sino intentamos crealo

  home = state_home();

  if(home==0) {
    aviso("\n(!) WARNING: HOME is not set, unable to save the session state\n");
    return;
    }

  dumppath=state_path(home, DUMP_DIR);
  optionspath=state_path(home, OPTIONS_DUMP);
  wordlistpath=state_path(home, WORDLIST_DUMP);
  dirlistpath=state_path(home, DIRLIST_DUMP);

  if(stat(dumppath, &buffer)<0) {
    if(mkpath(dumppath, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH)<0) {
      aviso("\n(!) WARNING: Error creating resume directory: %s (%s)\n", dumppath, strerror(errno));
      goto out;
      }
    }


  // Volcamos la estructura options

  if((dumpfile=dump_open(optionspath))==0) goto out;

  if(fwrite(&options, sizeof(struct opciones), 1, dumpfile)!=1) {
    aviso("\n(!) WARNING: Error writing session state file: %s (%s)\n", optionspath, strerror(errno));
    fclose(dumpfile);
    goto out;
    }

  if(dump_close(dumpfile, optionspath)<0) goto out;


  // Volcamos la wordlist

  if((dumpfile=dump_open(wordlistpath))==0) goto out;

  current=wordlist_base;

  while(current->siguiente!=0) {
    if(options.debuging>6) printf("[++++++] dump() WORD: %s\n", current->word);
    if(fprintf(dumpfile, "%s\n", current->word)<0) break;
    current=current->siguiente;
    }

  if(dump_close(dumpfile, wordlistpath)<0) goto out;


  // Volvamos la dirlist

  if((dumpfile=dump_open(dirlistpath))==0) goto out;

  current=dirlist_current;

  while(current->siguiente!=0) {
    if(options.debuging>6) printf("[++++++] dump() DIR: %s\n", current->word);
    if(fprintf(dumpfile, "%s\n", current->word)<0) break;
    current=current->siguiente;
    }

  dump_close(dumpfile, dirlistpath);


out:
  free(dumppath);
  free(optionspath);
  free(wordlistpath);
  free(dirlistpath);

}


/*
 * RESUME: Restaura el estado de una sesion de escaneo
 *
 */

void resume(void) {
  FILE *desc;
  char *home=NULL;
  char *dumppath=NULL;
  char *optionspath=NULL;
  char *wordlistpath=NULL;
  char *dirlistpath=NULL;

  resuming=1;
  home = state_home();

  if(home==0) {
    fatal("\n(!) FATAL: HOME is not set, unable to resume the session\n");
    }

  dumppath=state_path(home, DUMP_DIR);
  optionspath=state_path(home, OPTIONS_DUMP);
  wordlistpath=state_path(home, WORDLIST_DUMP);
  dirlistpath=state_path(home, DIRLIST_DUMP);

  // Recuperamos la estructura options

  if((desc=fopen(optionspath, "r"))==0) {
    fatal("\n(!) FATAL: Error opening input file: %s (%s)\n", optionspath, strerror(errno));
    }

  if(fread(&options, sizeof(struct opciones), 1, desc)!=1) {
    fatal("\n(!) FATAL: Error reading session state file: %s (%s)\n", optionspath,
          ferror(desc) ? strerror(errno) : "file is truncated");
    }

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

  dirlist_current=crea_wordlist_fich(dirlistpath);
  dirlist_base=dirlist_current;
  while(dirlist_current->siguiente!=0) { dirlist_current=dirlist_current->siguiente; }
  dirlist_final=dirlist_current;
  dirlist_current=dirlist_base;


  // Recuperamos la wordlist

  wordlist_current=crea_wordlist_fich(wordlistpath);
  wordlist_base=wordlist_current;
  while(wordlist_current->siguiente!=0) { wordlist_current=wordlist_current->siguiente; }
  wordlist_final=wordlist_current;
  wordlist_current=wordlist_base;
  while(wordlist_current->siguiente!=0 && strncmp(wordlist_current->word, options.current_word, STRING_SIZE-1)!=0) { wordlist_current=wordlist_current->siguiente; }

  if(wordlist_current->siguiente==0) {

    // La palabra guardada no esta en la wordlist: reiniciamos el directorio

    aviso("(!) WARNING: Word '%s' not found in the saved wordlist, restarting this directory\n", options.current_word);
    wordlist_current=wordlist_base;

    } else {

    // Avanzamos la wordlist en 1
    wordlist_current=wordlist_current->siguiente;

    }

  free(dumppath);
  free(optionspath);
  free(wordlistpath);
  free(dirlistpath);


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
  char *q = NULL, *r = NULL, *path = NULL, *up = NULL;
  int rv;

  rv = -1;

  if(strcmp(s, ".") == 0 || strcmp(s, "/") == 0) return(0);

  if((path = strdup(s)) == NULL) goto out;

  if((q = strdup(s)) == NULL) goto out;

  if((r = dirname(q)) == NULL) goto out;

  if((up = strdup(r)) == NULL) goto out;

  if((mkpath(up, mode) == -1) && (errno != EEXIST)) goto out;

  if((mkdir(path, mode) == -1) && (errno != EEXIST)) rv = -1;
    else rv = 0;

out:
  free(up);
  free(q);
  free(path);
  return(rv);

}

