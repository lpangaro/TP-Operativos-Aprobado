#include "../include/memoria.h"

// INICIALIZACION DE VARIABLES GLOBALES
void* MEMORIA_USUARIO = NULL;
int MEMORIA_USUARIO_EN_USO = 0;
uint8_t* bitmap_marcos = NULL;
int cantidad_marcos = 0;


// --------------------------------------- INICIALIZACION ---------------------------------------

/** Reserva bytes para la memoria de usuario. El tamaño está dictado por archivo de configuración.*/
void inicializar_memoria_usuario(){

    MEMORIA_USUARIO = calloc(1, tam_memoria());
    if (!MEMORIA_USUARIO) {
        perror("calloc USER_MEM");
        exit(EXIT_FAILURE);
    }
    
    log_debug(memoria_logger, "%d bytes reservados para MEMORIA_USUARIO", tam_memoria());
}



/** Reserva bytes para el bitmap de marcos.
 * El tamaño del bitmap se calcula por archivo de configuración TAM_MEMORIA / TAM_PAGINA.
*/
void inicializar_bitmap_marcos() {
    cantidad_marcos = tam_memoria() / tam_pagina(); // Por ejemplo: 4096 / 64 = 64 marcos

    // Cada bit representa un marco. Cantidad de bytes necesarios:
    int bytes_bitmap = (cantidad_marcos + 7) / 8; // Redondeo hacia arriba
    bitmap_marcos = calloc(bytes_bitmap, sizeof(uint8_t)); // Inicializa en 0 (todos libres)

    if (!bitmap_marcos) {
        log_error(memoria_logger, "No se pudo reservar memoria para el bitmap.");
        exit(EXIT_FAILURE);
    }

    log_debug(memoria_logger, "Bytes reservados para el bitmap de marcos: %d", bytes_bitmap);
}


// --------------------------------------- CONSULTAS DE MEMORIA ---------------------------------------



/** Bytes de la memoria de usuario en uso */
int memoria_usada(void){
    return MEMORIA_USUARIO_EN_USO;
}


/** Bytes de la memoria de usuario disponibles */
int memoria_disponible(void){
    return (tam_memoria() - MEMORIA_USUARIO_EN_USO);
}



// --------------------------------------- CONSULTAS DE TABLA DE PAGINAS  ---------------------------------------



// --------------------------------------- CONSULTAS DE BITMAP  ---------------------------------------

// Devuelve true si el marco está ocupado
bool marco_ocupado(int nro_marco) {
    int byte = nro_marco / 8;
    int bit  = nro_marco % 8;
    return (bitmap_marcos[byte] >> bit) & 1;
}

// Marca un marco como ocupado
void ocupar_marco(int nro_marco) {
    int byte = nro_marco / 8;
    int bit  = nro_marco % 8;
    bitmap_marcos[byte] |= (1 << bit);
}

// Marca un marco como libre
void liberar_marco(int nro_marco) {
    int byte = nro_marco / 8;
    int bit  = nro_marco % 8;
    bitmap_marcos[byte] &= ~(1 << bit);
}

// Devuelve el primer marco libre, o -1 si no hay
int buscar_marco_libre() {
    for (int i = 0; i < cantidad_marcos; i++) {
        if (!marco_ocupado(i)) return i;
    }
    return -1;
}
