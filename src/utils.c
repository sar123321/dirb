/*
 * DIRB
 *
 * utils.c - Utilidades varias
 *
 */

#include "dirb.h"


/*
 * FATAL: Muestra un mensaje de error y termina la ejecucion
 *
 */

void fatal(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);

  if(options.saveoutput && outfile!=0) {
    va_start(ap, fmt);
    vfprintf(outfile, fmt, ap);
    va_end(ap);
    }

  exit(-1);

}


/*
 * OPEN_FILE: Abre un fichero o termina la ejecucion si no es posible
 *
 */

FILE *open_file(const char *file, const char *mode, const char *desc) {
  FILE *fd;

  if((fd=fopen(file, mode))==0) fatal("\n(!) FATAL: Error opening %s: %s\n", desc, file);

  return fd;

}


/*
 * TERM_COLUMNS: Numero de columnas utilizables del terminal
 *
 */

int term_columns(void) {
  static int columns=0;
  struct winsize ws;

  if(columns==0) {
    if(ioctl(0, TIOCGWINSZ, &ws)!=0) {
      columns=79;
      } else {
      columns=ws.ws_col-1;
      }
    if(options.debuging>2) printf("[++] term_columns() COLUMNS: %d\n", columns);
    }

  return columns;

}


/*
 * CLEAR_LINE: Borra la linea actual del terminal
 *
 */

void clear_line(void) {

  if(options.silent_mode) return;

  printf("%*c\r", term_columns(), ' ');
  fflush(stdout);

}


/*
 * STR_COPY: Copia una cadena sobre un buffer de STRING_SIZE
 *
 */

void str_copy(char *dst, const char *src) {

  memset(dst, 0, STRING_SIZE);
  strncpy(dst, src, STRING_SIZE-1);

}


/*
 * STR_CAT: Concatena una cadena a un buffer de STRING_SIZE
 *
 */

void str_cat(char *dst, const char *src) {

  strncat(dst, src, STRING_SIZE-1-strlen(dst));

}


/*
 * CUT_RANGE: Elimina de una cadena el trozo delimitado por 2 punteros
 *
 */

static void cut_range(char *str, char *start, char *end) {
  char tmpstr[STRING_SIZE];
  int remain;

  remain=str+strlen(str)-end;
  strncpy(tmpstr, end, remain);
  strncpy(start, tmpstr, remain);
  memset(start+remain, 0, 1);

}


/*
 * IS_HTTP_URL: Comprueba si una cadena empieza por http:// o https://
 *
 */

int is_http_url(const char *url) {

  return (strncmp(url, "http://", 7)==0 || strncmp(url, "https://", 8)==0);

}


/*
 * URI_PATH: Salta el esquema y el host de una URL
 *
 */

char *uri_path(char *url) {
  char *ptr;
  int i;

  if(!is_http_url(url)) return url;

  for(i=0;i<3;i++) {
    ptr=(char *)strchr(url, '/');
    if(ptr!=0) url=ptr+1;
    }

  return url;

}


/*
 * NEXT_TOKEN: Obtiene el siguiente elemento de una lista separada por comas
 *
 */

int next_token(char **list, char *token) {
  char *ptr;

  if(*list==0 || **list=='\0') return 0;

  memset(token, 0, STRING_SIZE);
  strncpy(token, *list, STRING_SIZE-1);

  ptr=(char *)strchr(token, ',');

  if(ptr!=0) *ptr='\0';

  *list=*list+strlen(token);

  if(**list==',') (*list)++;

  return 1;

}


/*
 * WORDS_NEW: Crea un nodo vacio de una lista de palabras
 *
 */

struct words *words_new(void) {
  struct words *node;

  node=(struct words *)malloc(sizeof(struct words));
  memset(node, 0, sizeof(struct words));

  return node;

}


/*
 * WORDS_ADD: Guarda una palabra en el nodo actual y devuelve el siguiente
 *
 */

struct words *words_add(struct words *node, const char *word) {

  strncpy(node->word, word, STRING_SIZE-1);
  node->siguiente=words_new();

  return node->siguiente;

}


/*
 * WORDS_TAIL: Devuelve el ultimo nodo de una lista de palabras
 *
 */

struct words *words_tail(struct words *base) {
  struct words *ptr=base;

  while(ptr->siguiente!=0) ptr=ptr->siguiente;

  return ptr;

}


/*
 * WORDS_PRINT: Muestra una lista de palabras y devuelve el numero de elementos
 *
 */

int words_print(struct words *base) {
  struct words *ptr=base;
  int count=0;

  while(ptr->siguiente!=0) {
    IMPRIME("(%s)", ptr->word);
    ptr=ptr->siguiente;
    count++;
    }

  return count;

}


/*
 * WORDS_DEBUG: Volcado de una lista de palabras en modo debug
 *
 */

void words_debug(int level, const char *caller, const char *label, struct words *base) {
  struct words *ptr=base;

  if(options.debuging<=level) return;

  while(ptr->siguiente!=0) {
    printf("[%.*s] %s() %s: %s\n", level, "++++++++", caller, label, ptr->word);
    ptr=ptr->siguiente;
    }

}


/*
 * WORDS_FROM_FILE: Agrega a una lista las palabras contenidas en un fichero
 *
 */

struct words *words_from_file(const char *file, const char *desc, struct words *current, int skip_blanks, int *count) {
  FILE *fd;
  char cbuffer[STRING_SIZE];

  fd=open_file(file, "r", desc);

  while(!feof(fd)) {

    memset(cbuffer, 0, STRING_SIZE);

    // Leemos y limpiamos

    if(fgets(cbuffer, STRING_SIZE-1, fd)==0) {
      if(options.debuging>4) printf("[++++] words_from_file() Ending the parse of file: %s\n", file);
      break;
      }

    limpia_url(cbuffer);

    if(skip_blanks) {

      //comentario
      if(cbuffer[0]=='#') cbuffer[0]='\0';

      if(strlen(cbuffer)==0) continue;

      }

    // Metemos en la lista

    if(options.debuging>5) printf("[+++++] words_from_file() ADD_WORD: %s\n", cbuffer);

    current=words_add(current, cbuffer);

    if(count!=0) (*count)++;

    }

  fclose(fd);

  return current;

}


/*
 * LIMPIA_URL: Corta la cadena si contiene los caracteres (\r), (\n) o ( )
 *
 */

void limpia_url(char *limpia) {
  char *ptr;

  ptr=(char *)strchr(limpia, '\r');
  if(ptr!=0) *ptr='\0';
  ptr=(char *)strchr(limpia, '\n');
  if(ptr!=0) *ptr='\0';
  ptr=(char *)strchr(limpia, ' ');
  if(ptr!=0) *ptr='\0';

}


/*
 * BARRA: Añade una barra (/) al final de una cadena si no la tiene
 *
 */

void barra(char *barr) {

  if(barr[strlen(barr)-1]=='/') {
    if(options.debuging>5) printf("[+++++] barra() LAST = 0x2F\n");
    } else {
    strncat(barr, "\x2f", 1);
    }

}


/*
 * GUARDADIR: Guarda un directorio en la lista de directorios
 *
 */

void guardadir(char *direccion) {

  clear_line();
  IMPRIME("==> DIRECTORY: %s\n", direccion);
  options.recursion_level++;
  if(options.debuging>4) printf("[++++] guardadir() RECURSION_LEVEL: %d\n", options.recursion_level);
  dirlist_final=words_add(dirlist_final, direccion);
  existant=0;

}


/*
 * ELIMINA_DUPWORDS: Elimina elementos duplicados en una lista de palabras
 *
 */

void elimina_dupwords(struct words *puntero) {
  struct words *epun;
  struct words *next;
  struct words *prev;

  epun=puntero;

  prev=epun;

  next=epun->siguiente;

  while(epun->siguiente!=0) {

    if(
    (strncmp(epun->word, next->word, STRING_SIZE-1)==0 && !options.insensitive && next->siguiente!=0)
    ||
    (strncasecmp(epun->word, next->word, STRING_SIZE-1)==0 && options.insensitive && next->siguiente!=0)
    ) {

      if(options.debuging>4) printf("[++++] elimina_dupwords() DUP_WORD: %s - %s\n", epun->word, next->word);
    contador--;
      prev->siguiente=next->siguiente;
      free(next);
      next=prev->siguiente;

      // recursion_level--; (!) En caso de necesitar eliminar directorios duplicados

      } else {
      prev=next;
      next=next->siguiente;
      }

    if(next==0) {
      if(options.debuging>5) printf("[+++++] elimina_dupwords() FIN_loop\n");
      epun=epun->siguiente;
      prev=epun;
      next=epun->siguiente;
      }

    }

}



/*
 * ABRIR_FILE: Abre un fichero de output
 *
 */

FILE *abrir_file(char *file) {

  return open_file(file, "a", "output file");

}


/*
 * LOCATION_CMP: Compara 2 cabeceras Location
 *
 */

int location_cmp(char *A, char *B) {
  int result=0;

  A=uri_path(A);

  if(options.debuging>4) printf("[++++] location_cmp() A[%d]: '%s'\n", strlen(A), uri_decode(A));

  B=uri_path(B);

  if(options.debuging>4) printf("[++++] location_cmp() B[%d]: '%s'\n", strlen(B), uri_decode(B));

  result=strncmp(uri_decode(A), uri_decode(B), strlen(A)>strlen(B) ? strlen(A) : strlen(B));

  if(options.debuging>4) printf("[++++] location_cmp() RESULT: %d (%d)\n", result, strlen(A)>strlen(B) ? strlen(A) : strlen(B));

  return result;

}


/*
 * LOCATION_CLEAN: Limpia la cacebera location
 *
 */

void location_clean(char *cleaned, char *toelim) {
  char *ptr=0, *ptr2=0;
  char *A;

  if(options.debuging>3) printf("[+++] location_clean() TOCLEAN: %s | TOELIM: %s\n", cleaned, toelim);

  // Jump to uri-path
  A=uri_path(cleaned);

  // Remove session
  ptr=(char *)strchr(A, ';');
  if(ptr!=0) {
	ptr2=(char *)strchr(ptr, '?');
	if(ptr2==0) ptr2=cleaned+strlen(cleaned);
    cut_range(cleaned, ptr, ptr2);
    }

  // Remove string
  ptr=(char *)strstr(A, toelim);
  if(ptr!=0) {
    cut_range(cleaned, ptr, ptr+strlen(toelim));
    }

  if(options.debuging>3) printf("[+++] location_clean() CLEANED: %s\n", cleaned);

}


/*
 * CHECK_URL: Comprueba que la URL inicial tiene el formato correcto
 *
 */

void check_url(char *url) {

  if(options.debuging>4) printf("[++++] check_url() URL: %s\n", url);

  if(!is_http_url(url)) {
    fatal("\n(!) FATAL: Invalid URL format: %s\n    (Use: \"http://host/\" or \"https://host/\" for SSL)\n", url);
    }

}


/*
 * ISLISTABLE: Comprueba si un directorio es listable o no
 *
 */

int islistable(char *direccion) {

  listable=-1;
  get_url(direccion);

  if(listable==-1) listable=0;

  return listable;

}


/*
 * KBHIT: Comprueba si alguna tecla ha sido pulsada (no bloqueante)
 *
 */

char kbhit(void){
  struct timeval tv;
  fd_set read_fd;
  char key = 0;
  static struct termios term;

  tcgetattr(0, &term);
  term.c_lflag &= ~ICANON;
  tcsetattr(0, TCSANOW, &term);

  tv.tv_sec = 0;
  tv.tv_usec = 0;
  FD_ZERO(&read_fd);
  FD_SET(0, &read_fd);

  if(select(1, &read_fd, NULL, NULL, &tv) == -1) key = -1;

  if(FD_ISSET(0, &read_fd)) {
    read(0, &key, 1);
    } else {
  key = 0;
    }

  if(options.debuging>4) printf("[++++] kbhit() %d\n", key);

  return(key);
}


/*
 * CIERRE: Codigo de finalizacion
 *
 */

void cierre(void) {
  struct tm *ptr;
  time_t tm;

  tm = time(NULL);
  ptr = localtime(&tm);

  clear_line();
  IMPRIME("\n-----------------\n");

  IMPRIME("END_TIME: %s", asctime(ptr));
  IMPRIME("DOWNLOADED: %d - FOUND: %d\n", descargadas, encontradas);

  if(options.saveoutput) fclose(outfile);

  //curl_easy_cleanup(curl); // Segfaults on last cygwin :?

}


/*
 * CODE2STRING: Convierte un codigo en su cadena equivalente
 *
 */

char *code2string(struct code *a, u_int v) {
  int i=0;

  while(a[i].codenum!=v && a[i].codenum!=0xff) {
  i++;
  }

  return a[i].desc;

}


/*
 * INIT_EXTS: Inicializa el array de extensiones
 *
 */

void init_exts(void) {

  // Si no hay extensiones, creamos una vacia

  if(exts_num==0) {

    exts_current=words_new();
    exts_base=exts_current;

    exts_current=words_add(exts_current, "");

    exts_num=1;

  }

}


/*
 * URI_DECODE: Decodifica una cadena con caracteres uri-encoded
 *
 */

char *uri_decode(char *uri) {
  int i=0;
  int ptr=0;
  char *decoded;
  char hexa[3];
  char code;

  decoded=(char *)malloc(strlen(uri)+1);

  for(i=0;i<strlen(uri);i++) {

    switch(*(uri+i)) {
      case '%':
        memset(hexa, 0, 3);
        sprintf(hexa, "%c%c", *(uri+i+1), *(uri+i+2));
        i+=2;
        //printf("HEXA: %s\n", hexa);
        sscanf(hexa, "%x", (int *)&code);
        //printf("CODE: %c\n", code);
        *(decoded+ptr)=code;
        ptr++;
        break;
      default:
        *(decoded+ptr)=*(uri+i);
        ptr++;
        break;
      }

    }

  *(decoded+ptr)='\0';

  return decoded;

}


/*
 * COMPARE_STR: Devuelve la posicion del primer caracater diferente
 *
 */

int compare_str(char *A, char *B) {
  int i=0;

  for(i=0; i<strlen(A); i++) {
	if(A[i]!=B[i]) return i;
    }

  return 0;

}