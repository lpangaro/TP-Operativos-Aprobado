#include "../include/memoria.h"


// --------------------------------------- INICIALIZACION ---------------------------------------

// INICIALIZACION DE VARIABLES GLOBALES
void *MEMORIA_USUARIO = NULL;
int MEMORIA_USUARIO_EN_USO = 0;
uint8_t *BITMAP_MARCOS = NULL;
int CANTIDAD_MARCOS = 0;
int PAGINAS_TOTALES_PROCESO = 1;
int MAX_PROCESOS = 0;
t_dictionary *PROCESO_TABLAS = NULL;


/** Reserva bytes para la memoria de usuario.
 * El tamaño está explícito en configuración: TAM_MEMORIA.
 * */
void inicializar_MEMORIA_USUARIO(){

    MEMORIA_USUARIO = calloc(1, tam_memoria());
    if (!MEMORIA_USUARIO) {
        perror("calloc USER_MEM");
        exit(EXIT_FAILURE);
    }
    
    log_debug(memoria_logger, "%d bytes reservados para MEMORIA_USUARIO", tam_memoria());
}



/** Reserva bytes para el bitmap de marcos.
 * El tamaño se calcula por configuración: TAM_MEMORIA / TAM_PAGINA.
*/
void inicializar_BITMAP_MARCOS() {
    CANTIDAD_MARCOS = tam_memoria() / tam_pagina(); // Por ejemplo: 4096 / 64 = 64 marcos

    // Cada bit representa un marco. Cantidad de bytes necesarios:
    int bytes_bitmap = (CANTIDAD_MARCOS + 7) / 8; // Redondeo hacia arriba
    BITMAP_MARCOS = calloc(bytes_bitmap, sizeof(uint8_t)); // Inicializa en 0 (todos libres)

    if (!BITMAP_MARCOS) {
        log_error(memoria_logger, "No se pudo reservar memoria para el bitmap.");
        exit(EXIT_FAILURE);
    }

    log_debug(memoria_logger, "%d / %d = %d bytes reservados para el bitmap de marcos", tam_memoria(), tam_pagina(), bytes_bitmap);
}


/**inicializar_PROCESO_TABLAS
 * Utiliza la librería dictionary para llevar registro de los procesos y su tabla de página raíz.
 * key->value ==> pid->tabla_raiz 
*/
void inicializar_PROCESO_TABLAS()
{
    PROCESO_TABLAS = dictionary_create();

    if (!PROCESO_TABLAS) {
        log_error(memoria_logger, "dictionary_create");
        exit(EXIT_FAILURE);
    }

    log_debug(memoria_logger, "Diccionario PROCESO_TABLAS creado");
}


// --------------------------------------- FUNCIONES DE PROCESO_TABLAS ---------------------------------------


/* Crea un registro de pid y su tabla de páginas raíz */
bool registrarProceso(int pid, TABLA_PAGINAS *raiz)
{
    // Convertir PID a string
    char pid_str[16];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);

    // Insertar en el diccionario
    dictionary_put(PROCESO_TABLAS, pid_str, raiz);

    log_debug(memoria_logger, "Se creó la tabla de páginas raíz para el proceso %d", pid);

    return true;
}



// --------------------------------------- FUNCIONES DE MEMORIA ---------------------------------------



/** Bytes de la memoria de usuario en uso */
int memoria_usada(void){
    return MEMORIA_USUARIO_EN_USO;
}


/** Bytes de la memoria de usuario disponibles */
int memoria_disponible(void){
    return (tam_memoria() - MEMORIA_USUARIO_EN_USO);
}


void registrar_uso_memoria(int memoria_usada){
    MEMORIA_USUARIO_EN_USO += memoria_usada;

    log_debug(memoria_logger, "Se reservaron %d bytes de memoria, quedan %d bytes disponibles", memoria_usada, memoria_disponible());
}


void registrar_disponibilidad_memoria(int memoria_liberada){
    MEMORIA_USUARIO_EN_USO -= memoria_liberada;

    log_debug(memoria_logger, "Se liberaron %d bytes de memoria, quedan %d bytes disponibles", memoria_liberada, memoria_disponible());
}



// --------------------------------------- FUNCIONES DE TABLA DE PAGINAS  ---------------------------------------


TABLA_PAGINAS *crear_tabla_paginas(int nivel) {
    TABLA_PAGINAS *tp = calloc(1, sizeof(TABLA_PAGINAS));
    if (!tp) {
        perror("calloc TABLA_PAGINAS");
        exit(EXIT_FAILURE);
    }

    tp->entradas = calloc(entradas_por_tabla(), sizeof(ENTRADA_TP));
    if (!tp->entradas) {
        perror("calloc entradas");
        exit(EXIT_FAILURE);
    }

    log_debug(memoria_logger, "Tabla de páginas nivel %d creada", nivel);

    // Registro memoria en uso
    registrar_uso_memoria(sizeof(TABLA_PAGINAS) + entradas_por_tabla() * sizeof(ENTRADA_TP));

    bool es_hoja = (nivel == cantidad_niveles());

    for (uint32_t i = 0; i < entradas_por_tabla(); i++) {
        tp->entradas[i].nroPag = -1;
        tp->entradas[i].presente = false;
        tp->entradas[i].es_hoja = es_hoja;
        if (es_hoja) {
            tp->entradas[i].link.nroFrame = -1;
        } else {
            tp->entradas[i].link.sgteTP = NULL;  // subtabla aún no asignada
        }
    }

    return tp;
}




/* Calcula el índice a usar en “nivel_actual” para la página global “nro_pag” */
static uint32_t indice_nivel(uint32_t nro_pag,
                             uint8_t  nivel_actual,
                             uint8_t  niveles_tot) {
    uint32_t base = 1;
    for (uint8_t n = 0; n < niveles_tot - nivel_actual; ++n)
        base *= entradas_por_tabla();
    return (nro_pag / base) % entradas_por_tabla();
}

/* Crea recursivamente las sub-tablas que hagan falta y
   deja apuntada la entrada hoja al frame indicado.          */
void mapear_pagina(TABLA_PAGINAS *tabla,
                   uint32_t       nro_pag,
                   int            nro_frame,
                   uint8_t        nivel_actual)
{
    uint8_t niveles_tot = cantidad_niveles();
    uint32_t idx = indice_nivel(nro_pag, nivel_actual, niveles_tot);
    ENTRADA_TP *e = &tabla->entradas[idx];

    /* ¿Estás en último nivel? ⇒ hoja                          */
    if (nivel_actual == niveles_tot) {
        e->nroPag   = (int)nro_pag;
        e->presente = true;
        e->es_hoja  = true;
        e->link.nroFrame = nro_frame;
        return;
    }

    /* No es hoja: asegurar sub-tabla */
    if (!e->presente) {
        e->nroPag   = -1;
        e->presente = true;
        e->es_hoja  = false;
        e->link.sgteTP = crear_tabla_paginas(nivel_actual + 1);
    }

    /* Bajar un nivel */
    mapear_pagina(e->link.sgteTP, nro_pag, nro_frame, nivel_actual + 1);
}


// --------------------------------------- FUNCIONES DE BITMAP  ---------------------------------------



/* Devuelve un índice de frame libre o -1 si no hay espacio */
int reservar_frame_libre(void)
{
    for (int f = 0; f < CANTIDAD_MARCOS; ++f) {
        if (frame_libre(f)) {
            ocupar_frame(f);
            MEMORIA_USUARIO_EN_USO += tam_pagina();
            return f;
        }
    }
    return -1;   // memoria llena
}


// --------------------------------------- FINALIZACION  ---------------------------------------

void liberarMemoriaPaginacion(){
    free(MEMORIA_USUARIO);
    free(BITMAP_MARCOS);
    free(PROCESO_TABLAS);
}











// --------------------------------- no estoy segura de donde meter esto




//____________________________para memoria__________________________________//
void serializar_instruccion(t_instruccion *instruccion, t_buffer *buffer)
{    
/////////Quizas podriamos pensar en poner un pc /ṕid...
    cargar_int_al_buffer(buffer, instruccion->operacion); 
    cargar_int_al_buffer(buffer, instruccion->cantidad_parametros); 
    
    char** parametros = malloc(sizeof(char*) * instruccion->cantidad_parametros); // para el caso de INIT_PROC o IO que tienn dos parametros
    for (int i = 0; i < instruccion->cantidad_parametros; i++) {
        cargar_string_al_buffer(buffer, instruccion->parametros[i]);
    }

    free(parametros); 
}



// leer_instrucciones_desde_archivo NEW
bool leer_instrucciones_desde_archivo(char *nombre_archivo, int pid){
    char* path = string_new();
    string_append_with_format(&path, "%s%s", path_instrucciones(), nombre_archivo);
    
    /* 1. Abrir archivo */
    FILE* f = fopen(path, "r");
    if (!f) {
        log_error(memoria_logger, "No se pudo abrir el archivo %s", nombre_archivo);
        return false;
    }

    log_debug(memoria_logger, "Abrí el archivo");

    /* 2. Crear la tabla raíz del proceso */
    TABLA_PAGINAS* raiz = crear_tabla_paginas(1);
    registrarProceso(pid, raiz);
    
    log_debug(memoria_logger, "Creó tabla raíz del archivo que acaba de abrir");

    const size_t PAGE_SIZE = tam_pagina();
    /* Buffer de línea para getline */
    char    *line = NULL;
    size_t   len  = 0;

    /* Estado actual de llenado de página */
    int     frame_actual   = -1;
    size_t  offset_en_pag  = 0;
    uint32_t nro_pag       = 0;

    /* 3. Leer archivo línea por línea */
    while (getline(&line, &len, f) != -1) {
        char   *p       = line;

        log_debug(memoria_logger, "Linea: %s", line);
        
        size_t  quedan  = strlen(line);

        while (quedan > 0) {
            /* ¿Necesito una página nueva? */
            if (frame_actual == -1 || offset_en_pag == PAGE_SIZE) {
                
                frame_actual = reservar_frame_libre();
                
                if (frame_actual == -1) {
                    log_error(memoria_logger, "Memoria de Usuario agotada.\n");
                    free(line);
                    fclose(f);
                    return false;
                }

                offset_en_pag = 0;
                mapear_pagina(raiz, nro_pag++, frame_actual, 1);
            }

            size_t espacio = PAGE_SIZE - offset_en_pag;
            size_t a_copiar = quedan < espacio ? quedan : espacio;

            memcpy((uint8_t *)MEMORIA_USUARIO
                     + (frame_actual * PAGE_SIZE) + offset_en_pag,
                   p, a_copiar);

            p              += a_copiar;
            quedan         -= a_copiar;
            offset_en_pag  += a_copiar;

            /* Si colmé la página, fuerzo siguiente iteración a pedir otra */
            if (offset_en_pag == PAGE_SIZE)
                frame_actual = -1;
        }
    }

    free(line);
    fclose(f);
    return true;
}


/* 
void leer_instrucciones_desde_archivo(char *nombre_archivo, int pid_asociado) {
    char* path = string_new();
    string_append_with_format(&path, "%s%s", path_instrucciones(), nombre_archivo);
    FILE* nuevo_archivo = fopen(path, "r");

    if (nuevo_archivo == NULL) {
        log_error(memoria_logger, "Error al abrir el archivo");
        free(path);
        return;
    }

    t_instrucciones_proceso* instrucciones_pid = malloc(sizeof(t_instrucciones_proceso));
    instrucciones_pid->lista_instrucciones = list_create();
    instrucciones_pid->pid = pid_asociado;

    char *linea = malloc(100);

    while (fgets(linea, 100, nuevo_archivo) != NULL) {
        size_t len = strlen(linea);

        // Saltear líneas vacías o con solo espacios
        if (len == 0 || strspn(linea, " \t\r\n") == len) {
            continue;
        }

        if (linea[len - 1] == '\n') {
            linea[len - 1] = '\0';
        }

        log_debug(memoria_logger, "Línea original: %s", linea);

        char* contenido = strtok(linea, " ");
        if (contenido == NULL) {
            log_error(memoria_logger, "Línea vacía o sin tokens. Se ignora.");
            continue;
        }

        t_instruccion* instruccion = malloc(sizeof(t_instruccion));
        instruccion->operacion = obtener_operacion_cpu(contenido);
        instruccion->cantidad_parametros = get_cant_parametros(instruccion->operacion);

        if (instruccion->cantidad_parametros < 0) {
            log_error(memoria_logger, "Error: operación no reconocida. Se descarta la instrucción.");
            free(instruccion);
            continue;
        }

        instruccion->parametros = malloc(sizeof(char*) * instruccion->cantidad_parametros);

        for (int i = 0; i < instruccion->cantidad_parametros; i++) {
            contenido = strtok(NULL, " ");
            if (contenido == NULL) {
                log_error(memoria_logger, "Error: faltan parámetros para la instrucción. Se descarta.");
                for (int j = 0; j < i; j++) {
                    free(instruccion->parametros[j]);
                }
                free(instruccion->parametros);
                free(instruccion);
                goto continuar;
            }
            instruccion->parametros[i] = strdup(contenido);
        }

        list_add(instrucciones_pid->lista_instrucciones, instruccion);

    continuar:
        continue;
    }

    fclose(nuevo_archivo);
    list_add(lista_instrucciones_globales, instrucciones_pid);
    free(linea);
    free(path);
}
 */

