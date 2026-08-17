/*
 * DIRB
 *
 * get_url.c - Lee una url y devuelve una estructura con el resultado
 *
 */


#include "dirb.h"
#include "get_url.h"


/* Local Globales */

struct result estructura;
int in_word;


/*
 * SETOPT: curl_easy_setopt abortando si libcurl rechaza la opcion
 *
 */

#define SETOPT(opt, val) do { \
  CURLcode setopt_res=curl_easy_setopt(curl, opt, val); \
  if(setopt_res!=CURLE_OK) { \
    fatal("\n(!) FATAL: Error setting libcurl option " #opt ": %s\n", curl_easy_strerror(setopt_res)); \
    } \
  } while(0)


/*
 * CURL_ERROR: Describe el resultado de una peticion fallida
 *
 */

static const char *curl_error(CURLcode estado) {

  if(estado==CURLE_OK) return "Server returned no HTTP status code";

  return curl_easy_strerror(estado);

}


/*
 * FATAL_SCAN: Guarda el estado del escaneo y aborta con un error
 *
 */

static void fatal_scan(const char *formato, ...) {
  va_list args;

  fflush(stdout);

  va_start(args, formato);
  vfprintf(stderr, formato, args);
  va_end(args);

  if(options.saveoutput && outfile!=0) {
    va_start(args, formato);
    vfprintf(outfile, formato, args);
    va_end(args);
    }

  dump();
  cierre();
  exit(-1);

}


/*
 * GET_URL: Descarga una URL y devuelve una estrcutra con el resultado
 *
 */

struct result get_url(char *resp_url) {
  char host_header[STRING_SIZE];
  struct curl_slist *slist;
  CURLcode info;


// Inicializamos

  errores=0;
  in_word = 1;


retry:

  memset(&estructura, 0, sizeof(struct result));
  memset(host_header, 0, STRING_SIZE);
  strncpy(estructura.url,resp_url,STRING_SIZE-1);
  estructura.body_size=0;
  estructura.head_size=0;
  estructura.body_lines=0;
  estructura.head_lines=1;
  estructura.estado=-1;
  slist=0;


// Lanzamos la peticion

  if(curl==0) {
    fatal("\n(!) FATAL: libcurl is not initialized\n");
    }

  SETOPT(CURLOPT_URL, resp_url);
  SETOPT(CURLOPT_NOPROGRESS, 1);
  SETOPT(CURLOPT_TIMEOUT, TIMEOUT);
  SETOPT(CURLOPT_USERAGENT, options.agente);
  SETOPT(CURLOPT_HEADERFUNCTION, get_header);
  SETOPT(CURLOPT_WRITEFUNCTION, get_body);

  if(options.use_vhost) {
    strncpy(host_header, "Host: ", 6);
    strncat(host_header, options.vhost, STRING_SIZE-1-strlen(host_header));
    slist = curl_slist_append(slist, host_header);
    if(slist==0) fatal("\n(!) FATAL: Out of memory building the request headers\n");
    SETOPT(CURLOPT_HTTPHEADER, slist);
    }

  if(options.add_header) {
    slist = curl_slist_append(slist, options.header_string);
    if(slist==0) fatal("\n(!) FATAL: Out of memory building the request headers\n");
    SETOPT(CURLOPT_HTTPHEADER, slist);
    }

  if(options.use_proxy) {
    SETOPT(CURLOPT_PROXY, options.proxy);
    }

  if(options.use_proxypass) {
    SETOPT(CURLOPT_PROXYUSERPWD, options.proxypass_string);
    }

  if(options.use_pass) {
    SETOPT(CURLOPT_USERPWD, options.pass_string);
    }

  if(options.use_cookie) {
    SETOPT(CURLOPT_COOKIE, options.cookie);
    }

  if(options.verify_ssl==0) {
    SETOPT(CURLOPT_SSL_VERIFYPEER, 0);
    SETOPT(CURLOPT_SSL_VERIFYHOST, 0);
    //SETOPT(CURLOPT_SSLVERSION, 3);
    }


  estructura.estado=curl_easy_perform(curl);

  info=curl_easy_getinfo(curl, CURLINFO_HTTP_CODE, &estructura.codigo_http);

  if(info!=CURLE_OK) {
    estructura.codigo_http=0;
    if(options.debuging>3) printf("[+++] get_url() getinfo: %s\n", curl_easy_strerror(info));
    }

  if(slist!=0) {
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, NULL);
    curl_slist_free_all(slist);
    slist=0;
    }


  /* Controlamos el resultado */

  if(estructura.codigo_http==0) {
    errores++;

    if(options.debuging>3) printf("[+++] get_url() error: %s\n", curl_error(estructura.estado));

    if(errores>=MAX_FAILS) {
      if(!options.silent_mode) printf("                                                                               \r");
      fatal_scan("\n(!) FATAL: Too many errors connecting to host: %s\n"
                 "    (Possible cause: %s)\n", resp_url, curl_error(estructura.estado));
      }

    goto retry;
    }


  /* devolvemos la estructura */

  if(options.debuging>1) {
    printf("\nURL: %s\n", estructura.url);
    printf("ESTADO: %d\n", estructura.estado);
    printf("CODIGO_HTTP: %d\n", estructura.codigo_http);
    printf("HEAD_SIZE: %d\n", estructura.head_size);
    printf("HEAD_LINES: %d\n", estructura.head_lines);
    printf("BODY_SIZE: %d\n", estructura.body_size);
    printf("BODY_WORDS: %d\n", estructura.body_words);
    printf("BODY_LINES: %d\n", estructura.body_lines);
    printf("LOCATION: %s\n", estructura.location);
    printf("SERVER: %s\n", estructura.server);
    }

  return estructura;

}



/*
 * GET_HEADER: Funcion de manejo de las cabeceras
 *
 */

size_t get_header(void *ptr, size_t size, size_t nmemb, void *stream) {
  int len;
  int i;


  len=size*nmemb;

  /* DEBUG */

  if(options.debuging>4) printf("[++++] get_header() LEN: %d\n", len);
  if(options.debuging>6) printf("[++++++] get_header() HEADERS: %s\n", (char *)ptr);


  // Si tiene cabecera Location

  if(strncasecmp(ptr, "Location: ", 10)==0 || strncasecmp(ptr, "Content-Location: ", 18)==0) {
	if(strncasecmp(ptr, "Content-Location: ", 18)==0) ptr=ptr+8;
	ptr=ptr+10;
    strncpy(estructura.location, ptr, STRING_SIZE-1);
    limpia_url(estructura.location);
    if(options.debuging>3) printf("[+++] get_header() LOCATION = %s\n", estructura.location);
    }


  // Si tiene cabecera Server

  if(strncasecmp(ptr, "Server: ", 8)==0) {
    strncpy(estructura.server,ptr+8,STRING_SIZE-1);
    if(options.debuging>3) printf("[+++] get_header() SERVER = %s", estructura.server);
    }


  // Tamaño

  estructura.head_size+=len;


  // Numero de lines

  for(i=0;i<len;i++) {
        if(strncmp(ptr+i, "\n", 1)==0) estructura.head_lines++;
      }

  return len;

}




/*
 * GET_BODY: Funcion de manejo del cuerpo HTML
 *
 */

size_t get_body(void *ptr, size_t size, size_t nmemb, void *stream) {
  int len;
  int i;
  int c;

  len=size*nmemb;

  /* DEBUG */

  if(options.debuging>4) printf("[++++] get_body() LEN: %d\n", len);


  // Tenemos que mirar si es listable

  if(listable==-1) {

    if(strstr(ptr, "Parent Directory")!=0 || strstr(ptr, "Up To ")!=0 || strstr(ptr, "Atrás A ")!=0 || strstr(ptr, "Al directorio pri")!=0 || strstr(ptr, "Directory Listing For")!=0) {
    if(options.debuging>3) printf("[+++] get_body() Directory is listable\n");
    listable=1;
      }

    }


  // Contamos bytes, palabras y lineas

  for(i=0;i<len;i++) {

  estructura.body_size++;
    c=(char)*(char *)(ptr+i);

    switch(c) {
      case '\n':
        estructura.body_lines++;
      case '\r':
      case '\f':
      case '\t':
      case ' ':
      case '\v':
        if(in_word) {
          in_word = 0;
          estructura.body_words++;
        }
        break;
      default:
        in_word = 1;
        break;
    }

  }

  return len;

}


