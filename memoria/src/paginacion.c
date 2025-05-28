#include "../include/memoria.h"


/** Reserva el espacio en memoria de usuario. El tamaño está dictado por archivo de configuración.*/
void inicializar_memoria_usuario(){

    MEMORIA_USUARIO = calloc(1, tam_memoria());
    if (!MEMORIA_USUARIO) {
        perror("calloc USER_MEM");
        exit(EXIT_FAILURE);
    }
    
    log_debug(memoria_logger, "%d bytes reservados para MEMORIA_USUARIO", tam_memoria());
}


/** Bytes de la memoria de usuario en uso */
int memoria_usada(void){
    return MEMORIA_USUARIO_EN_USO;
}


/** Bytes de la memoria de usuario disponibles */
static inline size_t memoria_disponible(void){
    return (tam_memoria() - MEMORIA_USUARIO_EN_USO);
}