#include "../include/io_kernel.h"
#include "../include/kernel.h"
#include <commons/log.h>
#include <unistd.h>

extern t_log* kernel_logger;

void atender_io_kernel(void* arg) {
    int socket_cliente = (intptr_t)arg;
    while (control_key) {
        int cod_op = recibir_operacion(socket_cliente);

        switch (cod_op) {
            case MENSAJE: {
                char* mensaje = recibir_mensaje(socket_cliente);
                log_info(kernel_logger, "Mensaje de IO: %s", mensaje);
                free(mensaje);
                break;
            }
            case IO_PEDIDO: {
                int pid = recibir_entero(socket_cliente);
                int tiempo = recibir_entero(socket_cliente);
                log_info(kernel_logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo);
                usleep(tiempo * 1000); // Simular tiempo de IO
                enviar_operacion(IO_FINISHED, socket_cliente);
                enviar_entero(pid, socket_cliente);
                // Aquí el Kernel debería saber qué dispositivo terminó la IO
                // Podríamos enviar el nombre del dispositivo de vuelta o mantener un mapeo
                // Por ahora, lo perse como que el Kernel sabe a quién le envió la petición.
                // el Kernel debería llevar un registro de qué PID está usando qué IO.
                break;
            }
            case -1:
                log_error(kernel_logger, "El IO (socket %d) se desconecto.", socket_cliente);
                control_key = false;
                break;
            default:
                log_warning(kernel_logger, "Operacion desconocida de IO (socket %d).", cod_op);
                break;
        }
    }
    pthread_exit(NULL);
}
