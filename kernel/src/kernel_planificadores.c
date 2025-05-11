#include "../include/io_kernel.h"
#include "../include/kernel.h"
#include <commons/log.h>
#include <unistd.h>
#include "kernel_planificadores.h"
#include <commons/collections/dictionary.h>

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

// Crea un proceso de prueba
t_pcb* proceso_de_cpu(int cpu_id) {
    if (cola_ready == NULL)
        cola_ready = queue_create();

    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = cpu_id;
    pcb->estado_actual = EXEC;
    return pcb;
}

void simular_llamada_syscall_io(int cpu_id, char* nombre_io) {
    t_pcb* pcb_prueba = proceso_de_cpu(cpu_id);

    // Simulo una syscall IO válida de 10 segundos
    syscall_io(nombre_io, 10000, pcb_prueba);
}

void syscall_io(char* nombre_io, int tiempo, t_pcb* pcb) {
    t_pcb_io* pcb_io = malloc(sizeof(t_pcb_io));

    if (pcb_io == NULL) {
        log_error(kernel_logger, "Fallo al reservar memoria para PCB IO");
        return;
    }

    log_info(kernel_logger, "## (%d) - Solicitó syscall: IO", pcb->pid);

    // Verifico que exista el io
    if (!dictionary_has_key(ios, nombre_io)) {
        log_error(kernel_logger, "## (%d) - Intento de IO en dispositivo inexistente: %s", pcb->pid, nombre_io);
        pcb->estado_actual = EXIT;
        log_info(kernel_logger, "## (%d) Pasa del estado EXECUTE al estado EXIT", pcb->pid);
        free(pcb);
        free(pcb_io);
        return;
    }

    // Bloqeo la pcb y la encolo en el io solicitado
    pcb->estado_actual = BLOCKED;
    pcb_io->pcb = pcb;
    pcb_io->tiempo_io = tiempo;
    t_io* io = dictionary_get(ios, nombre_io);
    queue_push(io->procesos, pcb_io);

    log_info(kernel_logger, "## (%d) - Bloqueado por IO: %s", pcb->pid, nombre_io);
    log_info(kernel_logger, "## (%d) Pasa del estado EXECUTE al estado BLOCKED", pcb->pid);

    ejecutar_siguiente(nombre_io);
}

void ejecutar_siguiente(char* nombre_io) {
    //Me traigo la cola de procesos en espera de la io solicitada
    t_io* io = dictionary_get(ios, nombre_io);

    //Verifico si esa IO tiene procesos en espera
    if (io->procesos == NULL || queue_is_empty(io->procesos)) return;

    //Busco un dispositivo libre
    int socket_libre = -1;
    void buscar_libre(char* key, void* value) {
        t_dispositivo_io* disp = (t_dispositivo_io*)value;
        if (strcmp(disp->nombre_io, nombre_io) == 0 && disp->pcb_io == NULL) {
            socket_libre = atoi(key);
        }
    }
    dictionary_iterator(dispositivos, buscar_libre);

    if (socket_libre == -1) return; //El proceso debera esperar a que se libere algun dispositivo

    //Saco el proceso de la lista de espera en IO y lo asigno a ese dispositivo libre
    t_pcb_io* pcb_io = queue_pop(io->procesos);
    t_dispositivo_io* dispositivo_libre = dictionary_get(dispositivos, string_itoa(socket_libre));
    dispositivo_libre->pcb_io = pcb_io;

    //Ejecuto el proceso del respectivo dispositivo
    enviar_peticion_io(socket_libre, pcb_io->pcb->pid, pcb_io->tiempo_io);
    log_info(kernel_logger, "Se envió el proceso %d al dispositivo IO (%s)", pcb_io->pcb->pid, nombre_io);
}

void atender_fin_io(int socket) {
    //Me traigo el dispositivo que termino
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos, string_itoa(socket));
    if (dispositivo == NULL || dispositivo->pcb_io == NULL)
        return;

    //Extraigo su proceso que estaba ejecutando
    t_pcb_io* pcb_io = dispositivo->pcb_io;
    dispositivo->pcb_io = NULL;

    //Lo mando a Ready
    queue_push(cola_ready, pcb_io->pcb);
    log_info(kernel_logger, "## (%d) finalizó IO y pasa a READY", pcb_io->pcb->pid);

    //Ejecuto el siguiente en la espera de su IO
    ejecutar_siguiente(dispositivo->nombre_io);
}

void atender_desconexion_io(int socket) {
    //Me traigo el dispositivo que se desconecto
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos, string_itoa(socket));
    t_io* io = dictionary_get(ios, dispositivo->nombre_io);

    if (dispositivo == NULL) {
        log_error(kernel_logger, "Dispositivo IO no encontrado");
        return;
    }

    log_error(kernel_logger, "Un dispositivo IO (%s) se desconectó", dispositivo->nombre_io);

    if (dispositivo->pcb_io != NULL) {
        //Si dispositivo estaba ejecutando un proceso => lo mando a EXIT
        dispositivo->pcb_io->pcb->estado_actual = EXIT;
        log_info(kernel_logger, "## (%d) - Finaliza por desconexión de IO (%s)", dispositivo->pcb_io->pcb->pid, dispositivo->nombre_io);
    }

    //Lo elimino de mi diccionario de dispositivos
    dictionary_remove(dispositivos, string_itoa(socket));
    io->conectados--;

    if(io->conectados == 0){
        //Si es la ultimo dispositivo 
        //=> ELimino esa IO para que no se puedan encolar mas procesos en ella
        dictionary_remove(ios, dispositivo->nombre_io);
    }
}

void recibir_io(char* nombre_io, int socket) {
    t_io* io;
    t_dispositivo_io* dispositivo;

    //Creo la nueva IO si es que no estaba
    if (!dictionary_has_key(ios, nombre_io)) {
        io = malloc(sizeof(t_io));
        io->procesos = queue_create();
        io->conectados = 0;
        dictionary_put(ios, nombre_io, io);
    }

    //Creo el dispositivo y lo añado a mi diccionario
    dispositivo = malloc(sizeof(t_dispositivo_io));
    dispositivo->nombre_io = strdup(nombre_io);
    dispositivo->pcb_io = NULL;

    dictionary_put(dispositivos, string_itoa(socket), dispositivo);

    io = dictionary_get(ios, nombre_io);
    io->conectados++;

    log_info(kernel_logger, "Dispositivo I/O conectado: %s", nombre_io);
}

void enviar_peticion_io(int socket, int pid, int tiempo) {
    //Armo la solicitud
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    cargar_int_al_buffer(buffer, tiempo);
    t_paquete* paquete = crear_paquete(PAQUETE, buffer);

    //La envio
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

