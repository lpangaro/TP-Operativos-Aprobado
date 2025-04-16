#ifndef KERNEL_COMMUNICATIONS_H_
#define KERNEL_COMMUNICATIONS_H_

#include "so_commons/log.h"
#include <pthread.h>
#include "utils.h"
#include "kernel_connections.h"

// Definiciones de estructuras (podrían ir en un archivo separado si son más complejas)
typedef struct {
    t_log* log;
    int socket_cliente;
} t_conexion_args;

// Declaraciones de funciones para manejar las comunicaciones entrantes
void* manejar_conexion_io(void* args);
void* manejar_conexion_proceso(void* args);

#endif