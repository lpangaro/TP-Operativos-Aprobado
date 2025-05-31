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

/* 
TABLA_PAGINAS *obtenerTablaRaiz(int pid)
{
    char pid_str[16];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);

    return (TABLA_PAGINAS *) dictionary_get(PROCESO_TABLAS, pid_str);
}


void destruir_tabla_paginas_recursiva(TABLA_PAGINAS *tabla, int nivel_actual)
{
    if (tabla == NULL) return;

    int entradas = entradas_por_tabla();

    for (int i = 0; i < entradas; i++) {
        ENTRADA_TP *entrada = &tabla->entradas[i];

        if (!entrada->es_hoja) {
            // Solo tiene siguiente nivel si NO es el último nivel
            destruir_tabla_paginas_recursiva(entrada->siguiente_nivel, nivel_actual + 1);
        }

        // Si hay otra memoria asociada en la entrada, también deberías liberarla acá
        // Por ejemplo, si tenés bits adicionales dinámicos, punteros, etc.
    }

    // Libera el array de entradas
    free(tabla->entradas);

    // Libera la tabla en sí
    free(tabla);
}


void destruir_tabla_paginas(void *tabla)
{
    TABLA_PAGINAS *raiz = (TABLA_PAGINAS *)tabla;
    // Pasás nivel 1 si es raíz (puede mejorarse si querés más flexibilidad)
    destruir_tabla_paginas_recursiva(raiz, 1);
}
*/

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


/* 
bool borrarProceso(int pid)
{
    char pid_str[16];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);

    if (!dictionary_has_key(PROCESO_TABLAS, pid_str))
        return false;

    // Remover y destruir tabla raíz
    dictionary_remove_and_destroy(PROCESO_TABLAS, pid_str, (void*)destruir_tabla_paginas);
    return true;
}
 */

/**destruir_PROCESO_TABLAS()
 * Libera todas las tablas de páginas referenciadas por el diccionario, y luego libera el diccionario.
*/
/*
void destruir_PROCESO_TABLAS()
{
    dictionary_destroy_and_destroy_elements(PROCESO_TABLAS, (void*)destruir_tabla_paginas);
}
 */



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


/** mapear_pagina_a_marco
  *  - pid        : proceso dueño de la página
  *  - nroPagina  : número de página lógica (0..max)
  *  - nroFrame   : marco físico donde está/estará la página
  *
  *  Crea las tablas faltantes y sobreescribe el marco si la entrada ya existía.
  *
  *  Devuelve true en éxito, false si hubo error (pid negativo o nroPagina fuera de rango).
 */
/*
bool mapear_pagina_a_marco(int pid, uint32_t nroPagina, uint32_t nroFrame)
{
    if (pid < 0) return false;

    // --- 1. obtener (o crear) el ProcessInfo del PID ---
    char *key = pid_to_key(pid);
    TABLA_PAGINAS *info = dictionary_get(PROCESO_TABLAS, key);

    if (!info) {
        // Proceso nuevo → crear raíz y registrar
        TABLA_PAGINAS *root = crear_tabla_paginas(1);
        info = malloc(sizeof(ProcessInfo));
        if (!info) { perror("malloc ProcessInfo"); exit(EXIT_FAILURE); }

        info->pid  = pid;
        info->raiz = root;
        dictionary_put(PROCESO_TABLAS, key, info);   // el diccionario se queda con 'key'
    } else {
        // Ya existía → la key temporal no la usa el diccionario
        free(key);
    }

    TABLA_PAGINAS *tabla = info->raiz;

    // --- 2. recorrer/crear la ruta jerárquica ---
    uint32_t mask = (1u << BITS_POR_NIVEL) - 1;

    for (int nivel = 1; nivel <= cantidad_niveles(); nivel++) {

        // bits correspondientes a este nivel
        int shift = BITS_POR_NIVEL * (cantidad_niveles() - nivel);
        uint32_t indice = (nroPagina >> shift) & mask;

        ENTRADA_TP *entrada = &tabla->entradas[indice];

        // Si estamos en el último nivel (hoja) 
        if (nivel == cantidad_niveles()) {
            entrada->presente  = true;
            entrada->es_hoja   = true;
            entrada->nroPag    = nroPagina;
            entrada->link.nroFrame = nroFrame;   // ← sobreescribe si ya existía
            return true;
        }

        // Nivel intermedio
        if (!entrada->presente) {
            // No existía sub-tabla: la creamos
            entrada->link.sgteTP = crear_tabla_paginas(nivel + 1);
            entrada->presente    = true;
            entrada->es_hoja     = false;
        } else if (entrada->es_hoja) {
            // Inconsistencia: esperaba sub-tabla y hay marco
            fprintf(stderr,
                    "[MEM] Error: entrada (%d,%u) marcada hoja en nivel %d\n",
                    pid, indice, nivel);
            return false;
        }

        // Avanzamos al siguiente nivel
        tabla = entrada->link.sgteTP;
    }

    // Nunca debería llegar aquí
    return false;
}


void destruir_tabla_paginas(TABLA_PAGINAS *tp, uint8_t nivel)
{
    if (!tp) return;

    if (nivel < cantidad_niveles()) {
        for (uint32_t i = 0; i < entradas_por_tabla(); ++i) {
            ENTRADA_TP *entrada = &tp->entradas[i];
            if (entrada->presente && !entrada->es_hoja && entrada->link.sgteTP != NULL) {
                destruirTablaPaginas(entrada->link.sgteTP, nivel + 1);
                entrada->link.sgteTP = NULL;  // por seguridad
            }
        }
    }

    liberar_uso_memoria(sizeof(TABLA_PAGINAS) + entradas_por_tabla() * sizeof(ENTRADA_TP));
    free(tp->entradas);
    free(tp);
}

*/





// --------------------------------------- FUNCIONES DE BITMAP  ---------------------------------------

/* 
// Devuelve true si el marco está ocupado
bool marco_ocupado(int nro_marco) {
    int byte = nro_marco / 8;
    int bit  = nro_marco % 8;
    return (BITMAP_MARCOS[byte] >> bit) & 1;
}

// Marca un marco como ocupado
void ocupar_marco(int nro_marco) {
    int byte = nro_marco / 8;
    int bit  = nro_marco % 8;
    BITMAP_MARCOS[byte] |= (1 << bit);
}

// Marca un marco como libre
void liberar_marco(int nro_marco) {
    int byte = nro_marco / 8;
    int bit  = nro_marco % 8;
    BITMAP_MARCOS[byte] &= ~(1 << bit);
}

// Devuelve el primer marco libre, o -1 si no hay
int buscar_marco_libre() {
    for (int i = 0; i < CANTIDAD_MARCOS; i++) {
        if (!marco_ocupado(i)) return i;
    }
    return -1;
}
 */


// --------------------------------------- FINALIZACION  ---------------------------------------

void liberarMemoriaPaginacion(){
    free(MEMORIA_USUARIO);
    free(BITMAP_MARCOS);
    free(PROCESO_TABLAS);

}
