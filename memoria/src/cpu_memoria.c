#include "../include/cpu_memoria.h"
#include "../include/memoria.h"



// PENDIENTE adaptarla tal cual está manejar_operacion_kernel
int manejar_operacion_cpu(op_code_t operacion, int socket) {
    int size;

    // 1. Recibir tamaño del buffer
    if (recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(memoria_logger, "Error al recibir tamaño del buffer.");
        return -1;
    }

    // 2. Recibir el buffer en sí
    void* buffer = malloc(size);
    if (recv(socket, buffer, size, MSG_WAITALL) <= 0) {
        log_error(memoria_logger, "Error al recibir buffer.");
        free(buffer);
        return -1;
    }

    switch (operacion) {
        case CPU_M_HANDSHAKE:
            handle_handshake_cpu(buffer, socket);
            break;

        case CPU_M_SOLICITAR_INSTRUCCION:
            handle_solicitar_instruccion(buffer, socket);
            break;

        case CPU_M_ACCESO_TABLA_PAGINAS:
            handle_acceso_tabla_paginas(buffer, socket); 
            break;
            
        case CPU_M_LEER_MEMORIA:
            handle_leer_memoria(buffer, socket); 
            break;

        case CPU_M_ESCRIBIR_MEMORIA:
            handle_escribir_memoria(buffer, socket); 
            break;

        case CPU_M_LEER_PAGINA_COMPLETA:
            handle_leer_pagina_completa(buffer, socket); 
            break;

        case CPU_M_ESCRIBIR_PAGINA_COMPLETA:
            handle_escribir_pagina_completa(buffer, socket); 
            break;

        case CPU_M_ESCRIBIR_PAGINA_MODIFICADA:
            handle_escribir_pagina_completa(buffer, socket); 
            break;

        case CPU_M_ELIMINAR_TLB_POR_PROCESO:
            handle_escribir_pagina_completa(buffer, socket); 
            break;

        case CPU_M_ELIMINAR_CACHE_POR_PROCESO:
            handle_escribir_pagina_completa(buffer, socket); 
            break;

        default:
            log_error(memoria_logger, "Operación CPU desconocida: %d", operacion); break;
    }


    free(buffer);
    return 1;
}




void handle_handshake_cpu(void* buffer, int socket) {
    char* mensaje = (char*) buffer;
    log_debug(memoria_logger, "Handshake inicial con CPU. Mensaje recibido: %s", mensaje);
}

void handle_solicitar_instruccion(void* buffer, int socket){
    // ...
}

void handle_acceso_tabla_paginas(void* buffer, int socket){
    // ...
}

void handle_leer_memoria(void* buffer, int socket){
    printf("CPU solicita leer memoria!\n");
    fflush(stdout);
}

void handle_escribir_memoria(void* buffer, int socket){
    // ...
}

void handle_leer_pagina_completa(void* buffer, int socket){
    // ...
}

void handle_escribir_pagina_completa(void* buffer, int socket){
    // ...
}




/* 
void* escuchar_cpu_memoria() {
    dispositivos_cpu_conectados = dictionary_create();

    while (1) {
        int socket_cpu_nuevo = esperar_cliente(socket_memoria, memoria_logger, "Nuevo CPU conectado a MEMORIA");

        if (socket_cpu_nuevo == -1) {
            log_error(memoria_logger, "Fallo al aceptar una conexión CPU.");
            continue;
        }

        int* socket_ptr = malloc(sizeof(int));
        *socket_ptr = socket_cpu_nuevo;

        pthread_t hilo_cpu;
        pthread_create(&hilo_cpu, NULL, atender_cpu_memoria, socket_ptr);
        pthread_detach(hilo_cpu);

    }
    return NULL;
}
 */


void enviar_peticion_cpu(int socket_cpu_cliente, int pid, int tiempo) {

    t_buffer* buffer = crear_buffer();

    cargar_int_al_buffer(buffer, pid);
    cargar_int_al_buffer(buffer, tiempo);

    t_paquete* paquete = crear_paquete(PAQUETE, buffer);

    enviar_paquete(paquete, socket_cpu_cliente);

    eliminar_paquete(paquete);

}

void simular_peticion_cpu(char* dispositivo) {
    if (dictionary_has_key(dispositivos_cpu_conectados, dispositivo)) {

        int socket_cpu_cliente = (intptr_t)dictionary_get(dispositivos_cpu_conectados, dispositivo);

        enviar_peticion_cpu(socket_cpu_cliente, 100, 2000);

    } else {
        log_error(memoria_logger, "Intento de I/O en dispositivo inexistente: %s", dispositivo);
    }
}
/* 
void* atender_cpu_memoria(void* arg){
	bool control_key = 1;
	while (control_key) {
			int socket_cpu = *((int*)arg);

			int cod_op = recibir_operacion(socket_cpu);

			switch (cod_op) {

			case HANDSHAKE:
				// Recibo nombre interfaz mediante handshake       
				t_buffer* buffer = recibir_buffer(socket_cpu);
				char* nombre_dispositivo = extraer_string_del_buffer(buffer);

				log_info(memoria_logger, "Dispositivo CPU conectado: %s", nombre_dispositivo);

				// Lo guardo en el diccionario de interfaces CPU
				dictionary_put(dispositivos_cpu_conectados, nombre_dispositivo, (void*)(intptr_t)socket_cpu);

				if(strcmp(nombre_dispositivo, "disco") == 0){
					// Simular primer peticion a disco
					simular_peticion_cpu("disco");
				}

				eliminar_buffer(buffer);
				free(nombre_dispositivo);

				break;

			case PAQUETE:

				t_buffer* respuesta_buffer = recibir_buffer(socket_memoria);
				int pid = extraer_int_del_buffer(respuesta_buffer);
				char* nombre_interfaz = extraer_string_del_buffer(respuesta_buffer);

				if(dictionary_has_key(dispositivos_cpu_conectados, nombre_interfaz)){
					
					log_info(memoria_logger, "## (%d) finalizó IO en %s y pasa a READY", pid, nombre_interfaz);

					eliminar_buffer(respuesta_buffer); 
				}
			
				break;
			case -1:
				log_error(memoria_logger, "El CPU se desconecto. Terminando servidor");
				control_key = 0;
				break;
			default:
				log_warning(memoria_logger,"Operacion desconocida de CPU.");
				break;
		}
	}

    return NULL;	
}
 */