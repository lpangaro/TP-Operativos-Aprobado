
#include "../include/kernel_cpu.h"
#include "../include/cpu.h"

/**
 @fn atender_kernel_cpu_dispatch
 @brief Función específica para manejar las operaciones recibidas desde el socket de despacho del kernel.
 */



void atender_kernel_cpu_dispatch(t_log* cpu_logger) {
    
    while (true) {
        pthread_mutex_lock(&mutex_corriendo_hilos);
        bool seguir = corriendo_hilos;
        pthread_mutex_unlock(&mutex_corriendo_hilos);

        if (!seguir) break;

        int cod_op = recibir_operacion(socket_kernel_dispatch);

        switch (cod_op) {
            case HANDSHAKE:

            t_buffer* b_handshake_recv = recibir_buffer(socket_kernel_dispatch);
            int respuesta = extraer_int_del_buffer(b_handshake_recv);
            eliminar_buffer(b_handshake_recv);
            
            if(respuesta == RESULT_OK) {
                log_debug(cpu_logger, "\x1b[35mHANDSHAKE OK");
            }
            else {
                log_error(cpu_logger, "FALLO en HANDSHAKE");
                exit(-1);
            }
            break;
           
            case K_CPU_EXEC_PROCESO: 

                t_buffer* buffer = recibir_buffer(socket_kernel_dispatch);
                pid = extraer_int_del_buffer(buffer);
                pc = extraer_int_del_buffer(buffer);
                eliminar_buffer(buffer);

                log_debug(cpu_logger, "KERNEL me envio PID: %d y PC %d", pid, pc);
                
                fetch(cpu_logger); 
                
                break;
                
                case -1:
                log_error(cpu_logger, "El kernel (%d) se desconecto. Terminando servidor", socket_kernel_dispatch);
                pthread_mutex_lock(&mutex_corriendo_hilos);
                corriendo_hilos = false;
                pthread_mutex_unlock(&mutex_corriendo_hilos);
                break;

            default:
                log_error(cpu_logger, "Operacion desconocida de kernel (%d).", socket_kernel_dispatch);
            break;
        }
    }

    log_debug(cpu_logger, "FINALIZO HILO DISPATCH");
}

/**
 @fn atender_kernel_cpu_interrupt
 @brief Función específica para manejar las operaciones recibidas desde el socket de interrupciones del kernel.
 */void atender_kernel_cpu_interrupt(t_log* cpu_logger) {
    while (true) {
        pthread_mutex_lock(&mutex_corriendo_hilos);
        bool seguir = corriendo_hilos;
        pthread_mutex_unlock(&mutex_corriendo_hilos);

        if (!seguir) break;

        int cod_op = recibir_operacion(socket_kernel_interrupt);
        switch (cod_op) {
            case HANDSHAKE: {
                t_buffer* b_handshake_recv = recibir_buffer(socket_kernel_interrupt);
                int respuesta = extraer_int_del_buffer(b_handshake_recv);
                eliminar_buffer(b_handshake_recv);
                
                if(respuesta == RESULT_OK) {
                    log_debug(cpu_logger, "\x1b[35mHANDSHAKE OK");
                }
                else {
                    log_error(cpu_logger, "FALLO en HANDSHAKE");
                    exit(-1);
                }
                break;
            }

            case K_CPU_INTERRUPT_PROCESO: {
                t_buffer* buffer = recibir_buffer(socket_kernel_interrupt);

                pthread_mutex_lock(&mutex_interrupt);
                interrupt = true;
                pthread_mutex_unlock(&mutex_interrupt);

                eliminar_buffer(buffer);
                break;
            }

            case -1:
                log_error(cpu_logger, "El kernel (%d) se desconectó. Terminando servidor", socket_kernel_interrupt);

                pthread_mutex_lock(&mutex_corriendo_hilos);
                corriendo_hilos = false;
                pthread_mutex_unlock(&mutex_corriendo_hilos);
                break;

            default:
                log_error(cpu_logger, "Operación desconocida del kernel (%d).", socket_kernel_interrupt);
                break;
        }
    }

    log_debug(cpu_logger, "FINALIZÓ HILO INTERRUPT");
}
