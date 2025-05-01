#include "../include/kernel_cpu.h"
#include "../include/cpu.h"

void atender_kernel_cpu(int socket, const char* socket_name) {
    while (control_key) {
        int cod_op = recibir_operacion(socket);
        switch (cod_op) {
        case MENSAJE:
            // Manejar el caso MENSAJE si es necesario
            break;
        case PAQUETE:
            log_info(cpu_logger, "Me llegaron los siguientes valores desde %s:\n", socket_name);
            break;
        case -1:
            log_error(cpu_logger, "El kernel (%s) se desconecto. Terminando servidor", socket_name);
            control_key = 0;
            break;
        default:
            log_warning(cpu_logger, "Operacion desconocida de kernel (%s).", socket_name);
            break;
        }
    }
}
void atender_kernel_cpu_interrupt() {
    
    atender_kernel_cpu(socket_kernel_interrupt, "socket_kernel_interrupt");
}

void atender_kernel_cpu_dispatch() {
    atender_kernel_cpu(socket_kernel_dispatch, "socket_kernel_dispatch");
}
