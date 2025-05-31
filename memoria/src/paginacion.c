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


/**registrarProceso
 * Crea un registro de pid y su tabla de páginas raíz
 * En caso de existir, la actualiza.
*/
bool registrarProceso(int pid, TABLA_PAGINAS *raiz)
{
    // Convertir PID a string
    char pid_str[16];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);

    // Insertar (o actualizar) en el diccionario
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

    log_debug(memoria_logger, "Se usó %d memoria, y ahora quedan %d disponibles en Memoria", memoria_usada, MEMORIA_USUARIO_EN_USO);
}


void registrar_disponibilidad_memoria(int memoria_liberada){
    MEMORIA_USUARIO_EN_USO -= memoria_liberada;

    log_debug(memoria_logger, "Se reservaron %d bytes de memoria, quedan %d bytes disponibles", memoria_usada, memoria_disponible());
}



// --------------------------------------- FUNCIONES DE TABLA DE PAGINAS  ---------------------------------------


TABLA_PAGINAS *crear_tabla_paginas(int nivel) {
    log_debug(memoria_logger, "dentro de crear tabla de paginas");
    TABLA_PAGINAS *tp = calloc(1, sizeof(TABLA_PAGINAS));
    if (!tp) {
        perror("calloc TABLA_PAGINAS");
        exit(EXIT_FAILURE);
    }

    log_debug(memoria_logger, "antes de calloc entradas");

    tp->entradas = calloc(entradas_por_tabla(), sizeof(ENTRADA_TP));
    if (!tp->entradas) {
        perror("calloc entradas");
        exit(EXIT_FAILURE);
    }

    log_debug(memoria_logger, "Tabla de páginas nivel %d creada", nivel);

    // Registro memoria en uso
    registrar_uso_memoria(sizeof(TABLA_PAGINAS) + entradas_por_tabla() * sizeof(ENTRADA_TP));

    bool es_hoja = (nivel == cantidad_niveles());

    log_debug(memoria_logger, "antes del for loop");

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


static inline bool frame_libre(int frame) {
    return (BITMAP_MARCOS[frame / 8] &   (1u << (frame % 8))) == 0;
}
static inline void ocupar_frame(int frame) {
    BITMAP_MARCOS[frame / 8] |=  (1u << (frame % 8));
}
static inline void liberar_frame(int frame) {
    BITMAP_MARCOS[frame / 8] &= ~(1u << (frame % 8));
}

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
