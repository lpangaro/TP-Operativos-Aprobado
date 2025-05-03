#include "../include/cpu_memoria.h"
#include "../include/memoria.h"

void atender_cpu_memoria(){
    while (control_key) {
	    int cod_op = recibir_operacion(socket_cpu);
	    switch (cod_op) {
		case HANDSHAKE:
		// Recibo nombre interfaz mediante handshake       
		t_buffer* buffer = recibir_buffer(socket_cpu);
		char* nombre_dispositivo = extraer_string_del_buffer(buffer);

		log_info(memoria_logger, "Dispositivo CPU conectado: %s", nombre_dispositivo);

		// Lo guardo en el diccionario de interfaces CPU
		registrar_cpu_conectado(nombre_dispositivo, socket_cpu);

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

		if(existe_dispositivo_cpu(nombre_interfaz)){
			
			atender_fin_cpu(pid, nombre_interfaz);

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
}

void registrar_cpu_conectado(char* nombre_cpu, int socket_cpu_cliente) {
    dictionary_put(dispositivos_cpu_conectados, nombre_io, (void*)(intptr_t)socket_cpu_cliente);
}

bool existe_dispositivo_cpu(char* dispositivo) {
    return dictionary_has_key(dispositivos_cpu_conectados, dispositivo);
}

void simular_peticion_io(char* dispositivo) {
    if (existe_dispositivo_io(dispositivo)) {

        int socket_io_cliente = (intptr_t)dictionary_get(dispositivos_io_conectados, dispositivo);

        enviar_peticion_io(socket_io_cliente, 100, 2000);

    } else {
        log_error(kernel_logger, "Intento de I/O en dispositivo inexistente: %s", dispositivo);
    }
}

void enviar_peticion_io(int socket_io_cliente, int pid, int tiempo) {

    t_buffer* buffer = crear_buffer();

    cargar_int_al_buffer(buffer, pid);
    cargar_int_al_buffer(buffer, tiempo);

    t_paquete* paquete = crear_paquete(PAQUETE, buffer);

    enviar_paquete(paquete, socket_io_cliente);

    eliminar_paquete(paquete);

}