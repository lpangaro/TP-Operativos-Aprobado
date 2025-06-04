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



// Calcula el índice a usar en nivel_actual para la página global nro_pag
static int indice_nivel(int nro_pag, int nivel_actual, int niveles_tot) {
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
int obtener_numero_marco(int pid, int nro_pagina, int *camino_tabla_paginas)
{
    //TODO: nro_pagina no se usa, se puede eliminar
    // 1. Obtener tabla raíz del proceso
    char pid_str[16];
    snprintf(pid_str, sizeof pid_str, "%d", pid);
    TABLA_PAGINAS *raiz = dictionary_get(PROCESO_TABLAS, pid_str);

    if (raiz == NULL){
        log_error(memoria_logger, "No existe tabla de páginas raíz asociada al PID %d", pid);  
        return -1;
    }

    TABLA_PAGINAS *tabla_actual = &raiz;

    for (int nivel = 0; nivel < cantidad_niveles(); nivel++) {

        int indice = camino_tabla_paginas[nivel];

        // Busca entrada especificada entre todas las entradas de la tabla
        ENTRADA_TP *entrada = &tabla_actual->entradas[indice];

        // Si la entrada es hoja, devuelve el número de frame asociado al número de página presente en la entrada
        if (&entrada->es_hoja) {
            return (nivel == cantidad_niveles() - 1)
                        ? entrada->link.nroFrame
                        : -1;   // Inconsistencia (hoja prematura)

        // Si la entrada no es hoja, sobreescribe tabla_actual a la próxima tabla
        } else {
            if (&entrada->link.sgteTP == NULL) {
                // Si la entrada no es hoja pero no tiene una referencia a la próxima tabla de páginas, error
                return -1;
            } else {
                tabla_actual = entrada->link.sgteTP;
            }
        }
    }

    // Si el bucle termina sin devolver, la jerarquía es inconsistente
    return -1;
}




// traduce nº de página ➜ nº de frame
static int frame_de_pagina(TABLA_PAGINAS *raiz, uint32_t nro_pag)
{
    int niveles   = cantidad_niveles();          /* p.e. 2 o 3    */
    int entradas  = entradas_por_tabla();        /* p.e. 4, 8 …   */
    TABLA_PAGINAS *tp = raiz;

    for (int lvl = 1; lvl <= niveles; lvl++) {
        int idx = (nro_pag / (int)pow(entradas, niveles - lvl)) % entradas;

        ENTRADA_TP *e = &tp->entradas[idx];
        if (!e->presente)           /* página aún no cargada → page-fault   */
            return -1;

        if (e->es_hoja)
            return e->link.nroFrame;

        tp = e->link.sgteTP;        /* bajar un nivel                       */
    }
    return -1;                      /* no debería llegar aquí               */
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


// --------------------------------------- TESTING  ---------------------------------------

/**
 * Carga páginas dummy 1..cant para el proceso pid.
 * Devuelve 0 si todo OK, -1 en caso de error (sin frames, sin memoria).
 */
int cargar_pagina_dummy(char* char_pid, int int_pid, int cant)
{
    if (cant <= 0) return 0;

    /* 1. Obtener o crear raíz de tablas para el proceso  */
    TABLA_PAGINAS *raiz = dictionary_get(PROCESO_TABLAS, char_pid);

    if (raiz == NULL) {
        raiz = crear_tabla_paginas(1);
        if (!raiz) return -1;
        registrarProceso(int_pid, raiz);
    }

    // 2. Para cada página lógica 1..cant asignar tablas y frame
    for (int pag = 1; pag <= cant; ++pag) {

        // -------- Calcular índices de los 3 niveles -------- //
        // nivel 1: floor(pag / 4^2) % 4  (4^2 = 16) //
        int idx1 = (pag / 16) % entradas_por_tabla();

        // nivel 2: floor(pag / 4^1) % 4 //
        int idx2 = (pag / 4)  % entradas_por_tabla();

        // nivel 3: pag % 4 */
        int idx3 =  pag        % entradas_por_tabla();

        // -------- Navegar / crear nivel-1 -------- //
        ENTRADA_TP *e1 = &raiz->entradas[idx1];
        if (!e1->presente) {
            e1->nroPag   = -1;             // valor simbólico
            e1->presente = true;
            e1->es_hoja  = false;
            e1->link.sgteTP = crear_tabla_paginas(2);
            if (!e1->link.sgteTP) return -1;
        }
        TABLA_PAGINAS *lvl2 = e1->link.sgteTP;

        // -------- Navegar / crear nivel-2 -------- //
        ENTRADA_TP *e2 = &lvl2->entradas[idx2];
        if (!e2->presente) {
            e2->nroPag   = -1;
            e2->presente = true;
            e2->es_hoja  = false;
            e2->link.sgteTP = crear_tabla_paginas(3);
            if (!e2->link.sgteTP) return -1;
        }
        TABLA_PAGINAS *lvl3 = e2->link.sgteTP;

        // -------- Nivel-3 (hoja): asignar frame si falta -------- //
        ENTRADA_TP *e3 = &lvl3->entradas[idx3];
        if (!e3->presente) {
            int frame = reservar_frame_libre();
            if (frame < 0) {
                fprintf(stderr, "Sin marcos libres\n");
                return -1;
            }
            e3->nroPag    = pag;
            e3->presente  = true;
            e3->es_hoja   = true;
            e3->link.nroFrame = frame;
        }
    }

    return 0;
}
