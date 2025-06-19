#include "../include/cpu_kernel_dispatch.h"
#include "../include/kernel.h"
#include "../include/syscalls.h"
#include "../include/kernel_planificadores.h"

#include <commons/log.h>
#include <commons/string.h>

void* atender_cpu_kernel_dispatch(void* arg) {
    int socket_cpu_dispatch = *((int*)arg);
    free(arg);
    bool control_key = 1;
    while (control_key) {
        int cod_op = recibir_operacion(socket_cpu_dispatch);
        switch (cod_op) {

             case HANDSHAKE: // Recibo nombre interfaz 
                t_buffer* b_handshake_recv = recibir_buffer(socket_cpu_dispatch);
                int hand_recibido = extraer_int_del_buffer(b_handshake_recv);
                char* cpu_id = extraer_string_del_buffer(b_handshake_recv);
                
                t_buffer* b_handshake_respuesta = crear_buffer();

                if (hand_recibido == HAND_CPU_KERNEL_DIS) {
                    log_info(kernel_logger, "HANDSHAKE OK - ID de la CPU conectada: %s", cpu_id);

                    t_cpu* cpu = dictionary_get(cpus, cpu_id);

                    if (cpu == NULL) {
                        // No existe aún, la creamos
                        cpu = malloc(sizeof(t_cpu));
                        cpu->pcb = NULL;
                        dictionary_put(cpus, cpu_id, cpu); // Agregamos al diccionario
                    }

                    // Ya sea nueva o existente, actualizamos el socket de dispatch
                    cpu->socket_dispatch = socket_cpu_dispatch;

                    cargar_int_al_buffer(b_handshake_respuesta, RESULT_OK);
                }
                
                else {
                    log_error(kernel_logger, "No se pudo completar el HANDSHAKE con la CPU: %s", cpu_id);
                    log_error(kernel_logger, "Valor de HANDSHAKE recibido: %d, se esperaba: %d", hand_recibido, HAND_CPU_KERNEL_DIS);
                    
                    cargar_int_al_buffer(b_handshake_respuesta, RESULT_ERROR);
                }
                
                //Envio la respuesta del HAND
                t_paquete* paquete = crear_paquete(HANDSHAKE, b_handshake_respuesta);
                enviar_paquete(paquete, socket_cpu_dispatch);

                //libero memoria
                //eliminar_buffer(b_handshake_recv);
                free(cpu_id);
                
                break;
            

            case CPU_K_REPLANIFICAR: {
                break;
            }

            case CPU_K_INIT_PROC: {
                t_buffer* buffer = recibir_buffer(socket_cpu_dispatch);
                
                int pid = extraer_int_del_buffer(buffer);
                char* archivo = extraer_string_del_buffer(buffer);
                int tamanio = atoi(extraer_string_del_buffer(buffer));
                int pc_updated = extraer_int_del_buffer(buffer); // PC incrementado del CPU

                syscall_init_proc(pid, archivo, tamanio);
                
                // Para INIT_PROC, el proceso debe continuar ejecutando inmediatamente
                // Buscar el proceso y enviarlo de vuelta a la CPU
                pthread_mutex_lock(&mutex_cpus);
                t_cpu* cpu_actual = NULL;
                void buscar_cpu_con_pid(char* key, void* value) {
                    t_cpu* cpu = (t_cpu*)value;
                    if (cpu->socket_dispatch == socket_cpu_dispatch) {
                        cpu_actual = cpu;
                    }
                }
                dictionary_iterator(cpus, buscar_cpu_con_pid);
                
                if (cpu_actual && cpu_actual->pcb && cpu_actual->pcb->PID == pid) {
                    // Actualizar el PC del proceso con el PC incrementado del CPU
                    cpu_actual->pcb->PC = pc_updated;
                    // Enviar el proceso de vuelta para continuar ejecutando
                    enviar_peticion_cpu(socket_cpu_dispatch, pid, pc_updated);
                }
                pthread_mutex_unlock(&mutex_cpus);
                
                eliminar_buffer(buffer);
                free(archivo);
                break;
            }

            case CPU_K_SOLICITAR_IO: {
                t_buffer* buffer = recibir_buffer(socket_cpu_dispatch);
                
                int pid = extraer_int_del_buffer(buffer);
                int tiempo_ejecutado = extraer_int_del_buffer(buffer); // Nuevo: tiempo ejecutado
                char* dispositivo = extraer_string_del_buffer(buffer);
                int tiempo = atoi(extraer_string_del_buffer(buffer));
                int pc = extraer_int_del_buffer(buffer);
                
                // Buscar el PCB y actualizar estimación antes de hacer IO
                pthread_mutex_lock(&mutex_cpus);
                t_cpu* cpu_encontrada = NULL;
                void buscar_cpu_con_pid_io(char* key, void* value) {
                    t_cpu* cpu = (t_cpu*)value;
                    if (cpu->socket_dispatch == socket_cpu_dispatch && cpu->pcb && cpu->pcb->PID == pid) {
                        cpu_encontrada = cpu;
                    }
                }
                dictionary_iterator(cpus, buscar_cpu_con_pid_io);
                
                if (cpu_encontrada && cpu_encontrada->pcb) {
                    manejar_fin_burst_cpu(cpu_encontrada->pcb, tiempo_ejecutado);
                }
                pthread_mutex_unlock(&mutex_cpus);
                
                syscall_io(dispositivo, tiempo, pid, pc);

                eliminar_buffer(buffer);
                free(dispositivo);
                break;
            }

            case CPU_K_DUMP_MEMORY: {
                t_buffer* buffer = recibir_buffer(socket_cpu_dispatch);
                int pid = extraer_int_del_buffer(buffer);
                int tiempo_ejecutado = extraer_int_del_buffer(buffer); // Nuevo: tiempo ejecutado
                int pc_updated = extraer_int_del_buffer(buffer); // PC incrementado del CPU
                
                // Actualizar el PC del proceso antes de bloquearlo
                pthread_mutex_lock(&mutex_cpus);
                void actualizar_pc_proceso(char* key, void* value) {
                    t_cpu* cpu = (t_cpu*)value;
                    if (cpu->pcb && cpu->pcb->PID == pid) {
                        cpu->pcb->PC = pc_updated;
                        manejar_fin_burst_cpu(cpu->pcb, tiempo_ejecutado);
                    }
                }
                dictionary_iterator(cpus, actualizar_pc_proceso);
                pthread_mutex_unlock(&mutex_cpus);
                
                syscall_dump_memory(pid);
                
                // Para DUMP_MEMORY, el proceso se bloquea y luego se replanifica automáticamente
                // No necesitamos enviar nada de vuelta aquí
                
                eliminar_buffer(buffer);
                break;
            }

            case CPU_K_EXIT: {
                t_buffer* buffer = recibir_buffer(socket_cpu_dispatch);
                int pid = extraer_int_del_buffer(buffer);
                int tiempo_ejecutado = extraer_int_del_buffer(buffer); // Nuevo: tiempo ejecutado
                
                // Buscar el PCB y actualizar estimación antes de finalizar
                pthread_mutex_lock(&mutex_cpus);
                t_cpu* cpu_encontrada = NULL;
                void buscar_cpu_con_pid_exit(char* key, void* value) {
                    t_cpu* cpu = (t_cpu*)value;
                    if (cpu->socket_dispatch == socket_cpu_dispatch && cpu->pcb && cpu->pcb->PID == pid) {
                        cpu_encontrada = cpu;
                    }
                }
                dictionary_iterator(cpus, buscar_cpu_con_pid_exit);
                
                if (cpu_encontrada && cpu_encontrada->pcb) {
                    manejar_fin_burst_cpu(cpu_encontrada->pcb, tiempo_ejecutado);
                }
                pthread_mutex_unlock(&mutex_cpus);
                
                syscall_exit(pid);
                
                eliminar_buffer(buffer);
                
                break;
            }

            case CPU_K_SYSCALL_ERROR: { //TODO: este caso no tiene sentido porque desde cpu solo se envia si es uno de los casos anteriores
                t_buffer* buffer = recibir_buffer(socket_cpu_dispatch);
                int pid = extraer_int_del_buffer(buffer);
                syscall_error(pid);
                
                eliminar_buffer(buffer);
                break;
            }

            case -1:
                log_warning(kernel_logger, "El CPU (socket %d) se desconectó.", socket_cpu_dispatch);
                control_key = false;
                break;

            default:
                log_warning(kernel_logger, "Operacion desconocida de CPU Dispatch (socket %d).", socket_cpu_dispatch);
                break;
        }
    }
    return NULL;
}