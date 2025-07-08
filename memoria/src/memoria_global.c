#include "../include/memoria.h"

t_log* memoria_logger = NULL;
t_config* memoria_config = NULL;
int socket_server = -1;
t_dictionary* procesos = NULL; // Diccionario de instrucciones por PID
t_dictionary* METRICAS = NULL; // Diccionario de métricas por proceso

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
        log_debug(memoria_logger, "\nManejé operación de Kernel, socket cerrado.\n");

    // Si el que se conectó es una CPU --> Conexión persistente
    } else if (operacion >= CPU_M_HANDSHAKE && operacion <= CPU_M_ELIMINAR_CACHE_POR_PROCESO) {
        
        manejar_operacion_cpu(operacion, client_socket);
        
        while(true) {
            // log_debug(memoria_logger, "Mandó un mensaje una CPU");

            int bytes = recv(client_socket, &operacion, sizeof(op_code_t), 0);
            if (bytes <= 0) {
                log_warning(memoria_logger, "CPU desconectada.");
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


void aplicar_retardo_memoria(int operacion){
    // Multiplico por 1000 para convertir milisegundos a microsegundos. usleep() recibe microsegundos.
    int retardo = retardo_memoria() * 1000;
    
    // Si la petición fue un acceso a tabla de páginas de CPU, el retardo se aplica tantas veces como cantidad de niveles de paginación
    if(operacion == CPU_M_ACCESO_TABLA_PAGINAS){
        retardo *= cantidad_niveles();
    }

    usleep(retardo);

    float retardo_segundos = (float) retardo_memoria() / 1000;
    log_debug(memoria_logger, "Se aplicó retardo de memoria de %d milisegundos, o %f segundos", retardo_memoria(), retardo_segundos);
}


/**
 * Crea y devuelve un t_metricas inicializado en cero
*/
t_metricas* inicializar_metricas() {

    t_metricas* metricas = malloc(sizeof(t_metricas));
    if (metricas == NULL) {
        log_error(memoria_logger, "Fallo al reservar memoria para métricas");
        return NULL;
    }

    metricas->instrSolicitadas = 0;
    metricas->accesosTP = 0;
    metricas->subidasMP = 0;
    metricas->bajadasSWAP = 0;
    metricas->lecturas = 0;
    metricas->escrituras = 0;

    return metricas;
}



/**
 * Actualiza una métrica de un proceso en el dictionary global METRICAS.
 * @param pid Process ID
 * @param metrica La métrica a actualizar
 * @param valor La cantidad a adicionar
*/
void actualizar_metrica(int pid, int metrica, int valor){
    // Busco proceso en el dictionary global METRICAS
    char* pid_str = string_itoa(pid);
    t_metricas *metricas = dictionary_get(METRICAS, pid_str);
    free(pid_str);
    
    if(!metricas){
        log_error(memoria_logger, "No se encontró el dictionary de métricas para el proceso %d", pid);
        return; // ← AGREGAR RETURN PARA SALIR DE LA FUNCIÓN
    }
    
    switch(metrica){
        case accesoTP:
            metricas->accesosTP += valor;
            break;
        
        case instrSolicitadas:
            metricas->instrSolicitadas += valor;
            break;
        
        case subidasMP:
            metricas->subidasMP += valor;
            break;
        
        case bajadasSWAP:
            metricas->bajadasSWAP += valor;
            break;
        
        case lecturas:
            metricas->lecturas += valor;
            break;
        
        case escrituras:
            metricas->escrituras += valor;
            break;
        
        default:
            log_warning(memoria_logger, "Métrica desconocida: %d para proceso %d", metrica, pid);
            break;
    }
}