#include "../include/cpu_kernel_interrupt.h"
#include "../include/kernel.h"
#include "../include/kernel_planificadores.h"
#include "../include/syscalls.h"

void* atender_cpu_kernel_interrupt(void* arg) {
    int socket_cpu_interrupt = *((int*)arg);
    free(arg);
    bool control_key = 1;
    while (control_key) {
        int cod_op = recibir_operacion(socket_cpu_interrupt);
            switch (cod_op) {
            case MENSAJE:

            break;

            case HANDSHAKE: // Recibo nombre interfaz 
            t_buffer* b_handshake_recv = recibir_buffer(socket_cpu_interrupt);
            int hand_recibido = extraer_int_del_buffer(b_handshake_recv);
            char* cpu_id = extraer_string_del_buffer(b_handshake_recv);

            t_buffer* b_handshake_respuesta = crear_buffer();

            if (hand_recibido == HAND_CPU_KERNEL_INT) {
                log_info(kernel_logger, "ID de la CPU conectada: %s", cpu_id);

                t_cpu* cpu = dictionary_get(cpus, cpu_id);

                if (cpu == NULL) {
                    // No existe aún, la creamos
                    cpu = malloc(sizeof(t_cpu));
                    cpu->pcb = NULL;
                    dictionary_put(cpus, cpu_id, cpu); // Agregamos al diccionario
                }

                // Ya sea nueva o existente, actualizamos el socket de interrupt
                cpu->socket_interrupt = socket_cpu_interrupt;

                cargar_int_al_buffer(b_handshake_respuesta, RESULT_OK);
            }

            else {
                log_error(kernel_logger, "No se pudo completar el HANDSHAKE con la CPU: %s", cpu_id);
                log_error(kernel_logger, "Valor de HANDSHAKE recibido: %d, se esperaba: %d", hand_recibido, HAND_CPU_KERNEL_INT);

                cargar_int_al_buffer(b_handshake_respuesta, RESULT_ERROR);
            }

            //Envio la respuesta del HAND
            t_paquete* paquete = crear_paquete(HANDSHAKE, b_handshake_respuesta);
            enviar_paquete(paquete, socket_cpu_interrupt);

            //libero memoria
            free(cpu_id);

            break;
            
            case CPU_K_INTERRUPT_RESPONSE: {
                t_buffer* buffer = recibir_buffer(socket_cpu_interrupt);
                int pid = extraer_int_del_buffer(buffer);
                int tiempo_ejecutado = extraer_int_del_buffer(buffer);
                
                // Buscar el proceso y actualizarlo
                t_pcb* pcb = NULL;
                pthread_mutex_lock(&mutex_cola_ready);
                
                // El proceso ya debería estar en READY después de la interrupción
                t_list* lista_ready = list_create();
                while (!queue_is_empty(cola_ready)) {
                    t_pcb* proceso = queue_pop(cola_ready);
                    if (proceso->PID == pid) {
                        pcb = proceso;
                        manejar_fin_burst_cpu(pcb, tiempo_ejecutado);
                    }
                    list_add(lista_ready, proceso);
                }
                
                // Devolver procesos a la cola
                for (int i = 0; i < list_size(lista_ready); i++) {
                    queue_push(cola_ready, list_get(lista_ready, i));
                }
                list_destroy(lista_ready);
                pthread_mutex_unlock(&mutex_cola_ready);
                
                eliminar_buffer(buffer);
                break;
            }

            case PAQUETE:

                break;
            case -1:
                log_warning(kernel_logger, "El CPU se desconecto");
                control_key = 0;
                break;
            default:
                log_warning(kernel_logger,"Operacion desconocida de CPU Interrupt.");
                break;
        }
    }
    return NULL;
}