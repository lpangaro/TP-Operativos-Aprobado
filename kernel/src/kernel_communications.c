#include "kernel_communications.h"

void* manejar_conexion_io(void* args) {
    t_conexion_args* conexion_args = (t_conexion_args*) args;
    t_log* logger = conexion_args->log;
    int socket_io = conexion_args->socket_cliente;

    log_info(logger, "Se estableció una conexión con un módulo IO (socket: %d)", socket_io);

    // Codigo para comunicarse con el módulo IO

    free(conexion_args);
    return NULL;
}

void* manejar_conexion_proceso(void* args) {
    t_conexion_args* conexion_args = (t_conexion_args*) args;
    t_log* logger = conexion_args->log;
    int socket_proceso = conexion_args->socket_cliente;

    log_info(logger, "Se recibió una nueva conexión de proceso (socket: %d)", socket_proceso);

    // Codigo para recibir la información del nuevo proceso
    // (archivo de pseudocódigo, tamaño, etc.) y crear su PCB.

    free(conexion_args);
    return NULL;
}
