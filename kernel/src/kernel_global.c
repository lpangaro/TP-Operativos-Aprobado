#include "../include/kernel.h"


// Logger y config
t_log* kernel_logger = NULL;
t_config* kernel_config = NULL;
int PID = 0;

// Conexiones
char* IP_MEMORIA = NULL;
char* PUERTO_MEMORIA = NULL;
char* PUERTO_ESCUCHA_DISPATCH = NULL;
char* PUERTO_ESCUCHA_INTERRUPT = NULL;
char* PUERTO_ESCUCHA_IO = NULL;

// Configuraciones generales
char* ALGORITMO_CORTO_PLAZO = NULL;
char* ALGORITMO_INGRESO_A_READY = NULL;
double ALFA = 0.0;
int TIEMPO_SUSPENSION = 0;
char* LOG_LEVEL = NULL;

// File descriptors
int socket_memoria = -1;
int socket_cpu_dispatch = -1;
int socket_cpu_interrupt = -1;
int socket_kernel = -1;
int socket_kernel_dispatch = -1;
int socket_kernel_interrupt = -1;
int socket_io = -1;


// Estructuras de datos
t_queue* cola_new = NULL;
t_queue* cola_ready = NULL;
t_queue* cola_ready_suspend = NULL;
t_queue* cola_blocked_suspend = NULL;

t_dictionary * cpus_libres = NULL;
t_dictionary * cpus_ocupadas = NULL;


int proximo_pid = 0;

// Diccionario de Dispositivos IO
t_dictionary * dispositivos_io_conectados = NULL;
t_dictionary * dispositivos_io_bloqueados = NULL;

t_dictionary * dispositivos_cpu_dispatch_conectados = NULL;
t_dictionary * dispositivos_cpu_interrupt_conectados = NULL;

// Inicialización de diccionarios para CPU
t_dictionary * dispositivos_cpu_dispatch_bloqueados = NULL;
t_dictionary * dispositivos_cpu_interrupt_bloqueados = NULL;




void  init_primer_proceso(char* nombre_archivo, char* size){

    // Espera ENTER del usuario
    printf("Presione ENTER para crear y planificar el primer proceso...\n");
    getchar();
    int tamanio = atoi(size);
    t_pcb* PCB = crear_pcb(PID, nombre_archivo,tamanio);
    agregar_a_new(PCB);

    // Pedir confirmación a Memoria de que se puede pasar a READY el primer proceso
    int response = init_proceso_memoria(nombre_archivo, size);

    if (response < 0){
        log_error(kernel_logger, "No se puede inicializar primer proceso");
        abort();
    }

    //cambiar_estado_proceso(PID, NEW, READY)
}




// Uso una logica distinta para las queues de procesos
/* 
void mostrar_estado_colas() {
    const char* nombres_estados[NUM_ESTADOS] = {
        "NEW", "READY", "EXEC", "BLOCKED", "S_READY", "S_BLOCKED", "EXIT"
    };

    for (int estado = 0; estado < NUM_ESTADOS; estado++) {
        int cantidad = colas_sizes[estado];
        log_debug(kernel_logger, "Cola %s (%d procesos):", nombres_estados[estado], cantidad);

        if (cantidad == 0) {
            log_debug(kernel_logger, "    [vacía]");
            continue;
        }

        for (int i = 0; i < cantidad; i++) {
            PCB* proceso = colas_estado[estado][i];
            if (proceso != NULL) {
                // Mostrar PID, size y métricas de estado
                char buffer_me[128] = {0};
                strcat(buffer_me, "[");
                for (int j = 0; j < NUM_ESTADOS; j++) {
                    char temp[8];
                    snprintf(temp, sizeof(temp), "%d", proceso->ME[j]);
                    strcat(buffer_me, temp);
                    if (j < NUM_ESTADOS - 1) strcat(buffer_me, ",");
                }
                strcat(buffer_me, "]");

                log_debug(
                    kernel_logger,
                    "    PID=%d | size=%d | ME=%s",
                    proceso->PID,
                    proceso->size,
                    buffer_me
                );
            } else {
                log_debug(kernel_logger, "    [NULL]");
            }
        }
    }
} */