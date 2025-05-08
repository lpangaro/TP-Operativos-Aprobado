#include "../include/io_kernel.h"
#include "../include/kernel.h"
#include <commons/log.h>
#include <unistd.h>
#include "kernel_planificadores.h"

//Funciones comentadas, hay que modificarlas para poder implementarlas en nuestro tp.

t_pcb* crear_pcb(int pid, char* archivo, int tamanio) {
    /* t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->pc = 0;
    nuevo_pcb->estado_actual = NEW;
    log_info(kernel_logger, "## (%d) Se crea el proceso - Estado: NEW", pid);
    return nuevo_pcb; */
    return NULL;
}

void agregar_a_new(t_pcb* pcb) {
    /* list_add(cola_new, pcb); */
}

void planificador_largo_plazo() {
    /* while (control_key) {
        if (!list_is_empty(cola_new)) {
            t_pcb* pcb = list_first(cola_new);
            // Simulación de pedir a memoria (hay q modificar probablemente)
            enviar_operacion(INICIAR_PROCESO, socket_memoria);
            enviar_entero(pcb->pid, socket_memoria);
            char* archivo = "dummy.pseudocode"; // debería venir del INIT_PROC
            enviar_string(archivo, socket_memoria);
            enviar_entero(1024, socket_memoria); // Tamaño dummy

            int respuesta = recibir_operacion(socket_memoria);
            if (respuesta == OK) {
                list_remove(cola_new, 0);
                pcb->estado_actual = READY;
                list_add(cola_ready, pcb);
                log_info(kernel_logger, "## (%d) Pasa del estado NEW al estado READY", pcb->pid);
            } else {
                log_warning(kernel_logger, "Memoria rechazo la inicialización del PID: %d", pcb->pid);
                // En FIFO, se espera
            }
        }
        usleep(100000); // 100ms de espera
    } */
}

void planificador_corto_plazo() {
    /* while (control_key) {
        if (!list_is_empty(cola_ready) && !list_is_empty(cpus_libres)) {
            t_pcb* pcb = obtener_siguiente_ready();
            if (pcb != NULL) {
                despachar_a_cpu(pcb);
            }
        }
        usleep(100000); // 100ms de espera
    } */
}

t_pcb* obtener_siguiente_ready() {
    /* if (!list_is_empty(cola_ready)) {
        return list_remove(cola_ready, 0); // FIFO
    }*/
    return NULL; 
}

void despachar_a_cpu(t_pcb* pcb) {
    /* if (!list_is_empty(cpus_libres)) {
        int socket_cpu = (intptr_t)list_remove(cpus_libres, 0);
        pcb->estado_actual = EXEC;
        log_info(kernel_logger, "## (%d) Pasa del estado READY al estado EXEC", pcb->pid);
        enviar_operacion(EJECUTAR_PROCESO, socket_cpu);
        enviar_entero(pcb->pid, socket_cpu);
        enviar_entero(pcb->pc, socket_cpu);
        list_add(cpus_ocupadas, pcb);
        // La respuesta de la CPU se manejará en atender_cpu_kernel_dispatch
    } else {
        list_add(cola_ready, pcb); // Si no hay CPU libre, vuelve a READY
    } */
}

void manejar_syscall_init_proc(int pid, char* archivo, int tamanio) {
    /* t_pcb* nuevo_pcb = crear_pcb(pid, archivo, tamanio);
    agregar_a_new(nuevo_pcb); */
}


void finalizar_proceso(t_pcb* pcb) {
    /* // Informar a memoria
    enviar_operacion(FINALIZAR_PROCESO, socket_memoria);
    enviar_entero(pcb->pid, socket_memoria);
    recibir_operacion(socket_memoria); // Esperar confirmación

    pcb->estado_actual = EXIT;
    log_info(kernel_logger, "## (%d) - Finaliza el proceso", pcb->pid);
    free(pcb);
    // Intentar inicializar un nuevo proceso desde NEW
    intentar_inicializar_proceso(); */
}

void intentar_inicializar_proceso() {
    /* if (!list_is_empty(cola_new)) {
        t_pcb* pcb = list_first(cola_new);
        //En vez de enviar asi lo tenemos que hacer con la funcion enviar_paquete como esta hecho en
        //enviar_peticion_io
        enviar_operacion(INICIAR_PROCESO, socket_memoria);
        enviar_entero(pcb->pid, socket_memoria);
        char* archivo = "dummy.pseudocode"; 
        enviar_string(archivo, socket_memoria);
        enviar_entero(1024, socket_memoria); 

        int respuesta = recibir_operacion(socket_memoria);
        if (respuesta == OK) {
            list_remove(cola_new, 0);
            pcb->estado_actual = READY;
            list_add(cola_ready, pcb);
            log_info(kernel_logger, "## (%d) Pasa del estado NEW al estado READY", pcb->pid);
        }
    } */
} 


//------------------------------------------------Entrada Salida-------------------------------------------------

/* Kernel deberá conocer todos los módulos de IO conectados, 
qué procesos están ejecutando IO en cada módulo y todos los procesos que están esperando una IO determinada. */

// Crear una PCB de prueba
t_pcb* crear_pcb_de_prueba(int cpu_id) {
    cola_ready = queue_create(); 

    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = 5;
    pcb->estado_actual = EXEC;
    return pcb;
}

void simular_llamada_syscall_io(int cpu_id, char* nomble_dispositivo) {
    //TODO: hacer real la busqueda la PCB que esta en esa cpu
    t_pcb* pcb_prueba = crear_pcb_de_prueba(cpu_id); // TODO: buscar_pcb_cpu(cpu_id)

    // Simulo una syscall IO válida de 10 segundos
    syscall_io(nomble_dispositivo, 10000, pcb_prueba);
}

void syscall_io(char* nombre_dispositivo, int tiempo, t_pcb* pcb) {

    t_pcb_encolado_io* pcb_a_enconlar = malloc(sizeof(t_pcb_encolado_io));

    log_info(kernel_logger, "## (%d) - Solicitó syscall: IO", pcb->pid);
    
    if (pcb_a_enconlar == NULL) {
        log_error(kernel_logger, "Fallo al reservar memoria para PCB encolado");
        return;
    }

    //Valido que la IO solicitada exista en el sistema
    if (!dictionary_has_key(dispositivos_io_conectados, nombre_dispositivo)) {
        log_error(kernel_logger, "## (%d) - Intento de IO en dispositivo inexistente: %s", pcb->pid, nombre_dispositivo);
        pcb->estado_actual = EXIT;
        log_info(kernel_logger, "## (%d) Pasa del estado EXECUTE al estado EXIT", pcb->pid);
        free(pcb);
        free(pcb_a_enconlar);
        return;
    }

    //Aun si la IO esta bloqueada encolo el proceso
    
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos_io_conectados, nombre_dispositivo);
    
    pcb->estado_actual = BLOCKED;
    
    //Armo la pcb a encolar y la encolo
    pcb_a_enconlar->pcb = pcb;
    pcb_a_enconlar->tiempo_io = tiempo;
    queue_push(dispositivo->cola_bloqueados, pcb_a_enconlar);

    log_info(kernel_logger, "## (%d) - Bloqueado por IO: %s", pcb->pid, nombre_dispositivo);
    log_info(kernel_logger, "## (%d) Pasa del estado EXECUTE al estado BLOCKED", pcb->pid);

    //Si esta libre la IO, hago una ejecucion
    ejecutar_siguiente(nombre_dispositivo);
}

void atender_fin_io(char* nombre_dispositivo) {
    if (!dictionary_has_key(dispositivos_io_conectados, nombre_dispositivo)) return;

    t_dispositivo_io* dispositivo = dictionary_get(dispositivos_io_conectados, nombre_dispositivo);
    if (dispositivo == NULL) return;

    dictionary_remove(dispositivos_io_bloqueados, nombre_dispositivo);

    //Lo desencolo porque termino de ejecutar
    t_pcb_encolado_io* pcb_encolado = queue_pop(dispositivo->cola_bloqueados);
    if (pcb_encolado == NULL || pcb_encolado->pcb == NULL) return;

    //Lo muevo a ready
    log_info(kernel_logger, "## (%d) finalizó IO y pasa a READY", pcb_encolado->pcb->pid);
    queue_push(cola_ready, pcb_encolado->pcb);

    //Si esta libre la IO, hago una ejecucion
    ejecutar_siguiente(nombre_dispositivo);
    
}

void ejecutar_siguiente(char* nombre_dispositivo){

    if (!dictionary_has_key(dispositivos_io_bloqueados, nombre_dispositivo)) {

        t_dispositivo_io* dispositivo = dictionary_get(dispositivos_io_conectados, nombre_dispositivo);
        
        //Verifico si hay procesos encolados
        if(!queue_is_empty(dispositivo->cola_bloqueados)){
            //Me fijo el pcb que esta esperando en la cola
            t_pcb_encolado_io* primer_pcb = queue_peek(dispositivo->cola_bloqueados);

            //Bloqueo la IO y mando el proceso a ejecutar
            dictionary_put(dispositivos_io_bloqueados, nombre_dispositivo, (void*)1);
            enviar_peticion_io(dispositivo->socket, primer_pcb->pcb->pid, primer_pcb->tiempo_io);
        }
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

void atender_desconexion_io(int socket_io) {
    char* nombre_dispositivo = obtener_nombre_dispositivo_por_socket(socket_io);
    if (nombre_dispositivo == NULL) {
        log_error(kernel_logger, "No se pudo encontrar el dispositivo asociado al socket %d", socket_io);
        return;
    }

    t_dispositivo_io* dispositivo = dictionary_get(dispositivos_io_conectados, nombre_dispositivo);
    if (dispositivo == NULL) {
        log_error(kernel_logger, "Dispositivo %s no encontrado en el diccionario", nombre_dispositivo);
        free(nombre_dispositivo);
        return;
    }

    dictionary_remove(dispositivos_io_bloqueados, nombre_dispositivo);

    if (!queue_is_empty(dispositivo->cola_bloqueados)) {
        t_pcb_encolado_io* pcb_encolado = queue_pop(dispositivo->cola_bloqueados);
        if (pcb_encolado != NULL && pcb_encolado->pcb != NULL) {
            pcb_encolado->pcb->estado_actual = EXIT;
            log_info(kernel_logger, "## (%d) - Finaliza por desconexión de IO (%s)", pcb_encolado->pcb->pid, nombre_dispositivo);
        }
    }

    log_error(kernel_logger, "El IO (%s) se desconectó", nombre_dispositivo);
    free(nombre_dispositivo);
}

char* obtener_nombre_dispositivo_por_socket(int socket_io) {
    t_list* claves = dictionary_keys(dispositivos_io_conectados);
    char* resultado = NULL;

    for (int i = 0; i < list_size(claves); i++) {
        char* key = list_get(claves, i);
        t_dispositivo_io* disp = dictionary_get(dispositivos_io_conectados, key);
        if (disp && disp->socket == socket_io) {
            resultado = strdup(key);
            break;
        }
    }

    list_destroy(claves); 
    return resultado;
}
