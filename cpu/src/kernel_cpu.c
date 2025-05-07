
#include "../include/kernel_cpu.h"
#include "../include/cpu.h"

/**
 @fn atender_kernel_cpu_interrupt
 @brief Función específica para manejar las operaciones recibidas desde el socket de interrupciones del kernel.
 */
void atender_kernel_cpu_interrupt(t_log* cpu_logger) {
    bool control_key = 1;
    while (control_key) {
        op_code cod_op = recibir_operacion(socket_kernel_interrupt);
        switch (cod_op) {
            case HANDSHAKE:
            // Manejar el caso HANDSHAKE si es necesario
            break;
            case PAQUETE:
            log_info(cpu_logger, "Me llegaron los siguientes valores desde %d:\n", socket_kernel_interrupt);
            break;
            case -1:
            log_error(cpu_logger, "El kernel (%d) se desconecto. Terminando servidor", socket_kernel_interrupt);
            control_key = 0;
            break;
            default:
            log_warning(cpu_logger, "Operacion desconocida de kernel (%d).", socket_kernel_interrupt);
            break;
        }
    }
}

/**
 @fn atender_kernel_cpu_dispatch
 @brief Función específica para manejar las operaciones recibidas desde el socket de despacho del kernel.
 */


void atender_kernel_cpu_dispatch(t_log* cpu_logger) {
    bool control_key = 1;
    while (control_key) {
        op_code cod_op = recibir_operacion(socket_kernel_dispatch);
        switch (cod_op) {
            case HANDSHAKE:
            // Manejar el caso HANDSHAKE si es necesario
            break;
           
            case PCB_CONTEXTO: {
            t_PCB *pcb;
            op_code cod_op = recibir_operacion(*socket_kernel_dispatch);
            pcb = recibir_pcb(*socket_kernel_dispatch);
            int pid =  pcb->pid;
            int pc =    pcb->pc;
            comenzar_ciclo_instruccion(pcb);

            } break;
            case PAQUETE:
            log_info(cpu_logger, "Me llegaron los siguientes valores desde %d:\n", socket_kernel_dispatch);
            break;
            
            case -1:
            log_error(cpu_logger, "El kernel (%d) se desconecto. Terminando servidor", socket_kernel_dispatch);
            control_key = 0;
            break;

            default:
            log_warning(cpu_logger, "Operacion desconocida de kernel (%d).", socket_kernel_dispatch);
            break;
        }
    }
}








