#include "../include/memoria.h"

t_log* memoria_logger = NULL;
t_config* memoria_config = NULL;
int socket_server = -1;
t_dictionary* procesos = NULL; // Diccionario de instrucciones por PID

void* handle_connection(void* arg) {
    int client_socket = *((int*)arg);
    free(arg);  // Liberar la memoria para el socket

    int operacion = recibir_operacion(client_socket);

    // Según el código de operación, se aplica el retardo de memoria correspondiente
    aplicar_retardo_memoria(operacion);

    // Si el que se conectó es Kernel --> Conexión efímera
    if (operacion >= K_M_HANDSHAKE && operacion <= K_M_MEMORY_DUMP) { 

        manejar_operacion_kernel(operacion, client_socket);
        close(client_socket);

    // Si el que se conectó es una CPU --> Conexión persistente
    } else if (operacion >= CPU_M_HANDSHAKE && operacion <= CPU_M_ELIMINAR_CACHE_POR_PROCESO) {

        // PENDIENTE Agregar CPU a la lista de CPUs conectados
        
        manejar_operacion_cpu(operacion, client_socket);
        
        while(true) {
            // log_debug(memoria_logger, "Mandó un mensaje una CPU");

            int bytes = recv(client_socket, &operacion, sizeof(op_code_t), 0);
            if (bytes <= 0) {
                log_info(memoria_logger, "CPU desconectada.");
                break;
            }

            manejar_operacion_cpu(operacion, client_socket);
        }
        // close(client_socket);

    } else {
        log_error(memoria_logger, "Código de operación desconocido: %d", operacion);
        log_error(memoria_logger, "CPU desconectada");
        // close(client_socket);
    }

    return NULL;
}


void aplicar_retardo_memoria(operacion){
    // Multiplico por 1000 para convertir milisegundos a microsegundos. usleep() recibe microsegundos.
    int retardo = retardo_memoria() * 1000;
    
    if(operacion == CPU_M_ACCESO_TABLA_PAGINAS){
        retardo = retardo_memoria() * cantidad_niveles() * 1000;
    }

    usleep(retardo);

    float retardo_segundos = (float) retardo_memoria() / 1000;
    log_debug(memoria_logger, "Se aplicó retardo de memoria de %d milisegundos, o %f segundos", retardo_memoria(), retardo_segundos);
}