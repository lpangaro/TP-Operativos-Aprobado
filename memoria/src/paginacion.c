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

pthread_mutex_t mutex_memoria = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_reservar_memoria = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_bitmap = PTHREAD_MUTEX_INITIALIZER;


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


// --------------------------------------- FUNCIONES DE MEMORIA ---------------------------------------



/** Bytes de la memoria de usuario en uso */
int memoria_usada(void){
    pthread_mutex_lock(&mutex_memoria);
    int memoria_usada = MEMORIA_USUARIO_EN_USO;
    pthread_mutex_unlock(&mutex_memoria);

    return memoria_usada;
}


/** Bytes de la memoria de usuario disponibles */
int memoria_disponible(void){
    pthread_mutex_lock(&mutex_memoria);
    int memoria_disponible = (tam_memoria() - MEMORIA_USUARIO_EN_USO);
    pthread_mutex_unlock(&mutex_memoria);

    return memoria_disponible;
}


void registrar_uso_memoria(int memoria_usada){
    pthread_mutex_lock(&mutex_memoria);
    MEMORIA_USUARIO_EN_USO += memoria_usada;
    pthread_mutex_unlock(&mutex_memoria);

    log_debug(memoria_logger, "Se reservaron %d bytes de memoria, quedan %d bytes disponibles", memoria_usada, memoria_disponible());
}


void registrar_disponibilidad_memoria(int memoria_liberada){
    pthread_mutex_lock(&mutex_memoria);
    MEMORIA_USUARIO_EN_USO -= memoria_liberada;
    pthread_mutex_unlock(&mutex_memoria);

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



// Calcula el índice a usar en nivel_actual para la página global nro_pag
int indice_nivel(int nro_pag, int nivel_actual, int niveles_tot) {
    int base = 1;
    for (int n = 0; n < niveles_tot - nivel_actual; ++n)
        base *= entradas_por_tabla();
    
    return (nro_pag / base) % entradas_por_tabla();
}


/* Crea recursivamente las sub-tablas que hagan falta y
   deja apuntada la entrada hoja al frame indicado.          */
void mapear_pagina(TABLA_PAGINAS *tabla, int nro_pag, int nro_frame, int nivel_actual) {

    int niveles_tot = cantidad_niveles();
    int idx = indice_nivel(nro_pag, nivel_actual, niveles_tot);
    ENTRADA_TP *e = &tabla->entradas[idx];

    /* ¿Estás en último nivel? ⇒ hoja                          */
    if (nivel_actual == niveles_tot) {
        e->nroPag   = (int)nro_pag;
        e->presente = true;
        e->es_hoja  = true;
        e->link.nroFrame = nro_frame;

        log_debug(memoria_logger, "Mapeando página %d → frame %d (nivel %d)", nro_pag, nro_frame, nivel_actual);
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



/**
 * Busca el número de marco asociado al número de página,
 * siguiendo el camino correspondiente en las tablas de páginas.
 *
 * @param pid Process ID
 * @param nro_pagina Número de página calculado por la CPU.
 * @param camino_tabla_paginas   Array con las entradas a consultar en cada nivel
 *                   (tamaño fijo: CANTIDAD_NIVELES).
 *                   Se debe alocar memoria antes de llamar a la función.
 * @return nroFrame  Si la página está presente.
 *         -1       Si no está la página en el camino correspondiente.
 */
int obtener_numero_marco(int pid, int *camino_tabla_paginas)
{    
    char* pid_str = string_itoa(pid);
    TABLA_PAGINAS *raiz = dictionary_get(PROCESO_TABLAS, pid_str);
    free(pid_str);

    if (raiz == NULL){
        log_error(memoria_logger, "No existe tabla de páginas raíz asociada al PID %d", pid);  
        return -1;
    }

    TABLA_PAGINAS *tabla_actual = raiz; 

    for (int nivel = 0; nivel < cantidad_niveles(); nivel++) {

        int indice = camino_tabla_paginas[nivel];

        // Busca entrada especificada entre todas las entradas de la tabla
        ENTRADA_TP *entrada = &tabla_actual->entradas[indice];

        // Si la entrada es hoja, devuelve el número de frame asociado al número de página presente en la entrada
        if (entrada->es_hoja) {
            return (nivel == cantidad_niveles() - 1)
                        ? entrada->link.nroFrame
                        : -1;   // Inconsistencia (hoja prematura)

        // Si la entrada no es hoja, sobreescribe tabla_actual a la próxima tabla
        } else {
            if (entrada->link.sgteTP == NULL) {
                return -1;
            } else {
                tabla_actual = entrada->link.sgteTP;
            }
        }
    }

    // Si el bucle termina sin devolver, la jerarquía es inconsistente
    return -1;
}



TABLA_PAGINAS* obtenerTablaRaiz(int pid) {
    char key[16];
    snprintf(key, sizeof(key), "%d", pid);
    return (TABLA_PAGINAS*) dictionary_get(PROCESO_TABLAS, key);
}



void destruir_tabla_paginas_recursiva(TABLA_PAGINAS* tabla, int nivel) {
    if (!tabla) return;

    int entradas = entradas_por_tabla();
    bool es_hoja = (nivel == cantidad_niveles());

    for (int i = 0; i < entradas; i++) {
        ENTRADA_TP* entrada = &tabla->entradas[i];

        if (entrada->presente) {
            if (!es_hoja && entrada->link.sgteTP != NULL) {
                destruir_tabla_paginas_recursiva(entrada->link.sgteTP, nivel + 1);
            }

            // Si es hoja, opcionalmente liberar el frame (si usás gestión de frames dinámica)
            // ⚠️ Asegurate de que nroFrame sea válido antes de liberar
            // if (es_hoja && entrada->link.nroFrame != -1)
            //     liberar_frame(entrada->link.nroFrame);
        }
    }

    free(tabla->entradas); // ✅ Liberar el array de entradas
    free(tabla);           // ✅ Liberar la estructura principal
}




// --------------------------------------- FUNCIONES DE BITMAP  ---------------------------------------



/* Devuelve un índice de frame libre o -1 si no hay espacio */
int reservar_frame_libre(void)
{

    for (int f = 0; f < CANTIDAD_MARCOS; ++f) {

        pthread_mutex_lock(&mutex_bitmap);
        if (frame_libre(f)) {
            
            ocupar_frame(f);
            pthread_mutex_unlock(&mutex_bitmap);
        
            pthread_mutex_lock(&mutex_memoria);
            MEMORIA_USUARIO_EN_USO += tam_pagina();
            pthread_mutex_unlock(&mutex_memoria);
            
            return f;

        } else {
            pthread_mutex_unlock(&mutex_bitmap);
        }
    }

    return -1;
}

// Retorna true si el bit está en 1 (ocupado), false si está en 0 (libre)
bool esta_ocupado(int frame) {

    pthread_mutex_lock(&mutex_bitmap);
    bool esta_ocupado = (BITMAP_MARCOS[frame / 8] & (1u << (frame % 8))) != 0;
    pthread_mutex_unlock(&mutex_bitmap);

    return esta_ocupado;
}



// --------------------------------------- FINALIZACION  ---------------------------------------

void liberarMemoriaPaginacion(){
    free(MEMORIA_USUARIO);
    free(BITMAP_MARCOS);
    free(PROCESO_TABLAS);
}
