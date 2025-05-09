#include "memoria.h"

t_log* memoria_logger = NULL;
t_config* memoria_config = NULL;

// char* PUERTO_ESCUCHA = NULL;

// int TAM_MEMORIA = 0;
// int TAM_PAGINA = 0;
// int ENTRADAS_POR_TABLA = 0;
// int CANTIDAD_NIVELES = 0;
// int RETARDO_MEMORIA = 0;
// char* PATH_SWAPFILE = NULL;
// int RETARDO_SWAP = 0;
// char* LOG_LEVEL = NULL;
// char* DUMP_PATH = NULL;
// char* PATH_INSTRUCCIONES = NULL;

int socket_server = -1;
int socket_memoria = -1;
int socket_cpu = -1;
int socket_kernel = -1;

t_dictionary* dispositivos_cpu_conectados;




void* handle_connection(void* arg) {
    int client_socket = *((int*)arg);
    free(arg);  // Liberar la memoria para el socket

    op_code_t operacion;

    // Recibir el código de operación (permite distinguir tipo de cliente)
    if (recv(client_socket, &operacion, sizeof(int), 0) <= 0) {
        log_error(memoria_logger, "Error al recibir código de operación inicial.");
        close(client_socket);
        return NULL;
    }

    log_debug(memoria_logger, "Código de operación recibido: %d", operacion);

    // Si el que se conectó es Kernel --> Conexión efímera
    if (operacion >= K_M_HANDSHAKE && operacion <= K_M_MEMORY_DUMP) { 

        log_debug(memoria_logger, "Mandó un mensaje Kernel");
        manejar_operacion_kernel(operacion, client_socket);
        close(client_socket);

    // Si el que se conectó es una CPU --> Conexión persistente
    } else if (operacion >= CPU_M_HANDSHAKE && operacion <= CPU_M_ELIMINAR_CACHE_POR_PROCESO) {
        
        manejar_operacion_cpu(operacion, client_socket);  // manejar la primera operación
        
        while(true) {
            log_debug(memoria_logger, "Mandó un mensaje una CPU");

            int bytes = recv(client_socket, &operacion, sizeof(op_code_t), 0);  // recv se bloquea esperando bytes nuevos
            if (bytes <= 0) {
                log_info(memoria_logger, "CPU desconectada.");
                break;
            }
            manejar_operacion_cpu(operacion, client_socket);
        }
        close(client_socket);

    } else {
        log_error(memoria_logger, "Código de operación desconocido: %d", operacion);
        close(client_socket);
    }

    return NULL;
}
