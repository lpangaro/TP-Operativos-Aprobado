#include "../include/io_kernel.h"
#include "../include/kernel.h"

void* atender_io_kernel(void* arg){
    int socket_io = *((int*)arg);
    free(arg);

    while (control_key) {
        int cod_op = recibir_operacion(socket_io);

        switch (cod_op) {
        case MENSAJE:
            break;
        case PAQUETE:
            // Recibo nombre interfaz mediante handshake       
            t_buffer* buffer = recibir_buffer(socket_io);
            char* nombre_dispositivo = extraer_string_del_buffer(buffer);

            log_info(kernel_logger, "Dispositivo I/O conectado: %s", nombre_dispositivo);

            // Lo guardo en el diccionario de interfaces io
            registrar_io_conectado(nombre_dispositivo, socket_io);

            eliminar_buffer(buffer);
            free(nombre_dispositivo);

            break;
        case -1:
            log_error(kernel_logger, "El IO se desconecto. Terminando servidor");
            control_key = 0;
            break;
        default:
            log_warning(kernel_logger, "Operacion desconocida de IO.");
            break;
        }
    }
    return NULL;
}
