#include "../include/cpu.h"

/**
* @fn    main
* @brief Punto de entrada del programa. Inicializa logs, configuración y conexiones, y luego cierra los recursos.
* @param argc Cantidad de argumentos pasados al programa.
* @param argv Array de argumentos pasados al programa.
* @return Código de salida del programa.
*/
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Falta el identificador de la CPU.\nUso: %s [identificador]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char* cpu_id = argv[1];

    t_log* logger = inicializar_logger(cpu_id);
    inicializar_config();
    
    conexiones(cpu_id, logger);

    cerrar_cpu();
    
    return EXIT_SUCCESS;
}

/**
* @fn    fetch
* @brief Solicita la instrucción correspondiente a un PID y un Program Counter (PC) a memoria.
* @param pid Identificador del proceso.
* @param pc Program Counter del proceso.
* @return Puntero a la instrucción obtenida.
*/
t_instruccion* fetch(int pid, int pc, t_log* cpu_logger) {
    char* mensaje = string_from_format("## PID: %d - FETCH - Program Counter: %d", pid, pc);
    log_info(cpu_logger, "%s", mensaje);
    free(mensaje);
    t_instruccion* instruccion = solicitar_instruccion_a_memoria(pc, pid);
    
    return instruccion;
}

/**
* @fn    solicitar_instruccion_a_memoria
* @brief Envía un PID y un PC a memoria para solicitar la instrucción correspondiente.
* @param pc Program Counter del proceso.
* @param pid Identificador del proceso.
* @return Puntero a la instrucción obtenida.
*/
t_instruccion* solicitar_instruccion_a_memoria(int pc, int pid) {
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    cargar_int_al_buffer(buffer, pc);

    t_paquete* paquete = crear_paquete(PAQUETE, buffer);

    enviar_paquete(paquete, socket_memoria);

    eliminar_paquete(paquete);
    eliminar_buffer(buffer);

    // Recibo la instrucción de memoria
    t_buffer* buffer2 = crear_buffer(); // TODO: ver si ponemos alguna parte en otra función así no tenemos buffer1 y buffer2
    buffer2->stream = recibir_buffer(socket_memoria);

    t_instruccion* instruccion = deserializar_instruccion_solicitada(buffer2); // buffer: PID | PC | WRITE 0 EJEMPLO_DE_ENUNCIADO
    
    eliminar_buffer(buffer2);

    return instruccion;
}

/**
* @fn    deserializar_instruccion_solicitada
* @brief Deserializa una instrucción recibida en un buffer.
* @param buffer Puntero al buffer que contiene la instrucción serializada.
* @return Puntero a la instrucción deserializada.
*/
t_instruccion* deserializar_instruccion_solicitada(t_buffer* buffer) {
    int desplazamiento = 0;

    t_instruccion* instruccion_deserializada = malloc(sizeof(t_instruccion));

    memcpy(&(instruccion_deserializada->operacion), buffer->stream + desplazamiento, sizeof(t_operacion));
    desplazamiento += sizeof(t_operacion);

    memcpy(&(instruccion_deserializada->cantidad_parametros), buffer->stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    instruccion_deserializada->parametros = malloc(instruccion_deserializada->cantidad_parametros * sizeof(char*));
    for (int i = 0; i < instruccion_deserializada->cantidad_parametros; i++) {
        int len;
        memcpy(&len, buffer->stream + desplazamiento, sizeof(int)); // El largo del siguiente string
        desplazamiento += sizeof(int);
        
        instruccion_deserializada->parametros[i] = malloc(len); // Pido memoria para ese espacio
        memcpy(instruccion_deserializada->parametros[i], buffer->stream + desplazamiento, len); // Copio el parámetro
        desplazamiento += len;
    }

    return instruccion_deserializada;
}
