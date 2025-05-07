#include "../include/cpu_kernel_interrupt.h"
#include "../include/kernel.h"

void* atender_cpu_kernel_interrupt(void* arg) {
	int socket_cpu_interrupt = *((int*)arg);
    free(arg);
	bool control_key =1;
    while (control_key) {
	    int cod_op = recibir_operacion(socket_cpu_interrupt);
			switch (cod_op) {
			case MENSAJE:
			
				break;
				case HANDSHAKE:

				// Recibo nombre interfaz mediante handshake       
				t_buffer* buffer = recibir_buffer(socket_cpu_interrupt);
				char* nombre_dispositivo = extraer_string_del_buffer(buffer);
	
				log_info(kernel_logger, "Dispositivo CPU_Interrupt conectado: %s", nombre_dispositivo);
	
				// Lo guardo en el diccionario de interfaces io
				dictionary_put(dispositivos_cpu_interrupt_conectados, nombre_dispositivo, (void*)(intptr_t)socket_cpu_interrupt);
	
				eliminar_buffer(buffer);
				free(nombre_dispositivo);

			case PAQUETE:
				
				break;
			case -1:
				log_error(kernel_logger, "El CPU se desconecto. Terminando servidor");
				control_key = 0;
				break;
			default:
				log_warning(kernel_logger,"Operacion desconocida de CPU Interrupt.");
				break;
		}
	}
    return NULL;
}