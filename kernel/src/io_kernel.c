#include "../include/io_kernel.h"
#include "../include/kernel.h"
#include "../include/kernel_planificadores.h"
#include <commons/log.h>
#include <unistd.h>

void* atender_io_kernel(void* arg){
    int socket_io = *((int*)arg);
    free(arg);
    bool control_key = 1;
    while (control_key) {
        int cod_op = recibir_operacion(socket_io);

        switch (cod_op) {
        case HANDSHAKE:
            //Nuevo IO conectado

			// Recibo nombre interfaz mediante handshake       
            t_buffer* buffer = recibir_buffer(socket_io);
            char* nombre_dispositivo = extraer_string_del_buffer(buffer);

            log_info(kernel_logger, "Dispositivo I/O conectado: %s", nombre_dispositivo);

            // Lo guardo en el diccionario de interfaces io
            t_dispositivo_io* disp = malloc(sizeof(t_dispositivo_io));
            disp->socket = socket_io;
            disp->cola_bloqueados = queue_create();
            dictionary_put(dispositivos_io_conectados, nombre_dispositivo, disp);

            //Cada que voy a conectar un disposivo simulo una syscall
            simular_llamada_syscall_io(0, nombre_dispositivo); //Simulo que la cpu 0 hace la syscall

            // Verifico si tiene procesos en cola para ejecutarlos
            ejecutar_siguiente(nombre_dispositivo);

			eliminar_buffer(buffer);
            free(nombre_dispositivo);

            break;

        case FIN_IO:

			t_buffer* respuesta_buffer = recibir_buffer(socket_io);
			char* nombre_interfaz = extraer_string_del_buffer(respuesta_buffer);

			atender_fin_io(nombre_interfaz);
            
			eliminar_buffer(respuesta_buffer); 

            break;

        case -1:
            atender_desconexion_io(socket_io);
            control_key = 0;
            
            break;

        default:
            log_warning(kernel_logger, "Operacion desconocida de IO.");
            break;
        }
    }
    return NULL;
}
