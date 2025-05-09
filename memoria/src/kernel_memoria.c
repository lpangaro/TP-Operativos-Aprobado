#include "../include/kernel_memoria.h"
#include "../include/memoria.h"



int manejar_operacion_kernel(op_code_t operacion, int socket) {
    int size;

    // Recibir tamaño del buffer
    if (recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(memoria_logger, "Error al recibir tamaño del buffer.");
        return -1;
    }

    // Recibir el buffer en sí
    void* buffer = malloc(size);
    if (recv(socket, buffer, size, MSG_WAITALL) <= 0) {
        log_error(memoria_logger, "Error al recibir buffer.");
        free(buffer);
        return -1;
    }

    // Distinguir entre posibles mensajes de Kernel
    switch (operacion) {
        case K_M_HANDSHAKE:
            handle_handshake_kernel(buffer, socket);
            break;

        case K_M_INIT_PROCESO:
            handle_init_proceso(buffer, socket);
            break;

        case K_M_SUSPENDER_PROCESO:
            handle_suspender_proceso(buffer, socket);
            break;

        case K_M_REANUDAR_PROCESO:
            handle_finalizar_proceso(buffer, socket);
            break;

        case K_M_FINALIZAR_PROCESO:
            handle_finalizar_proceso(buffer, socket);
            break;

        case K_M_MEMORY_DUMP:
            handle_memory_dump(buffer, socket);
            break;

        default:
            log_error(memoria_logger, "Operación Kernel desconocida: %d", operacion); break;
    }

    free(buffer);
    return 1;
}





void handle_handshake_kernel(void* buffer, int socket) {
    char* mensaje = (char*) buffer;

    if(strcasecmp(mensaje, "Soy Kernel")){
        log_debug(memoria_logger, "Handshake inicial con Kernel. Mensaje recibido: %s", mensaje);
        //enviar_mensaje(M_K_RESPUESTA_OK, "OK", socket);
    } else {
        //enviar_mensaje(M_K_RESPUESTA_ERROR, "Se esperaba handshake inicial, no se leyó el string esperado.", socket);
    }
}


void handle_init_proceso(void* buffer, int socket){

    if (true){
        //enviar_mensaje(M_K_INIT_PROCESO_OK, "OK", socket);
    } else {
        //enviar_mensaje(M_K_RESPUESTA_ERROR, "Error", socket);
    }
}


void handle_suspender_proceso(void* buffer, int socket){
    if (true){
        // enviar_mensaje(M_K_PROCESO_SUSPENDIDO, "OK", socket);
    } else {
        // enviar_mensaje(M_K_RESPUESTA_ERROR, "Error", socket);
    }
}


void handle_finalizar_proceso(void* buffer, int socket){
    if (true){
        // enviar_mensaje(M_K_PROCESO_FINALIZADO, "OK", socket);
    } else {
        // enviar_mensaje(M_K_RESPUESTA_ERROR, "Error", socket);
    }}


void handle_memory_dump(void* buffer, int socket){
    if (true){
        // enviar_mensaje(M_K_DUMP_FINALIZADO, "OK", socket);
    } else {
        // enviar_mensaje(M_K_RESPUESTA_ERROR, "Error", socket);
    }}




void atender_kernel_memoria(){
	bool control_key = 1;
    while (control_key) {
	    int cod_op = recibir_operacion(socket_kernel);
	    switch (cod_op) {
	    case MENSAJE:
		
		    break;
	    case PAQUETE:
		
		    log_info(memoria_logger, "Me llegaron los siguientes valores:\n");
		
		    break;
	    case -1:
		    log_error(memoria_logger, "El kernel se desconecto. Terminando servidor");
		    control_key = 0;

			break;
	    default:
		    log_warning(memoria_logger,"Operacion desconocida de kernel.");
		    break;
	}
}}