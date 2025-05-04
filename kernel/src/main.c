#include "../include/kernel.h"
#include <readline/readline.h>
#include <readline/history.h>

void* planificador_largo_plazo_thread(void* arg);
void* planificador_corto_plazo_thread(void* arg);
 
void* esperar_multiples_clientes(char* modulo) {
    int socket_cliente;
    if (strcmp(modulo, "CPU Dispatch") == 0) {
        socket_cliente = esperar_cliente(socket_kernel_dispatch, kernel_logger, modulo);
        list_add(cpus_libres, (void*)socket_cliente);
    } else if (strcmp(modulo, "CPU Interrupt") == 0) {
        esperar_cliente(socket_kernel_interrupt, kernel_logger, modulo);
        // Podríamos guardar el socket si fuera necesario para enviar interrupciones específicas
    } else if (strcmp(modulo, "I/O") == 0) {
        socket_cliente = esperar_cliente(socket_kernel, kernel_logger, modulo);
        // Aquí deberíamos recibir el nombre del dispositivo IO en el handshake
        // y registrarlo utilizando registrar_io_conectado
        int cod_op = recibir_operacion(socket_cliente);
        if (cod_op == MENSAJE) {
            char* nombre_io = recibir_mensaje(socket_cliente);
            if (nombre_io != NULL) {
                dictionary_put(dispositivos_io_conectados, nombre_io, socket_cliente);
                log_info(kernel_logger, "IO Conectado: %s", nombre_io);
                free(nombre_io);
            } else {
                log_error(kernel_logger, "Error al recibir el nombre del dispositivo IO.");
                close(socket_cliente);
            }
        } else {
            log_warning(kernel_logger, "Handshake de IO incorrecto.");
            close(socket_cliente);
        }
    }
    pthread_exit(NULL);
}

void* planificador_largo_plazo_thread(void* arg) {
    planificador_largo_plazo();
    pthread_exit(NULL);
}

void* planificador_corto_plazo_thread(void* arg) {
    planificador_corto_plazo();
    pthread_exit(NULL);
}

void inicializar_kernel() {
    cola_new = list_create();
    cola_ready = list_create();
    dispositivos_io_bloqueados = dictionary_create();
    cpus_libres = list_create();
    cpus_ocupadas = list_create();
    dispositivos_io_conectados = dictionary_create();
}


int main(int argc, char* argv[]) {
    kernel_logger = log_create("kernel.log", "LOGGER KERNEL", 1, LOG_LEVEL_INFO);
    if (kernel_logger == NULL) {
        perror("Fallo en KERNEL logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }

    kernel_config = config_create("kernel.config");
    if (kernel_config == NULL) {
        perror("Fallo en KERNEL config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }

    // Para las conexiones
    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(kernel_config, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_IO");

    // Para otras cositas
    ALGORITMO_CORTO_PLAZO = config_get_string_value(kernel_config, "ALGORITMO_CORTO_PLAZO");
    ALGORITMO_INGRESO_A_READY = config_get_string_value(kernel_config, "ALGORITMO_INGRESO_A_READY");
    ALFA = config_get_double_value(kernel_config, "ALFA");
    TIEMPO_SUSPENSION = config_get_int_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");

    inicializar_kernel();

    /* CONEXIONES */
    socket_kernel_dispatch = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger, "KERNEL DISPATCH INICIADO COMO SERVIDOR.");
    socket_kernel_interrupt = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger, "KERNEL INTERRUPT INICIADO COMO SERVIDOR.");
    socket_kernel = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger, "KERNEL INICIADO esperando a I/O.");
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);

    // Esperar conexiones
    pthread_t hilo_espera_cpu_dispatch;
    pthread_create(&hilo_espera_cpu_dispatch, NULL, (void*)esperar_multiples_clientes, (void*)"CPU Dispatch");
    pthread_detach(hilo_espera_cpu_dispatch);

    pthread_t hilo_espera_cpu_interrupt;
    pthread_create(&hilo_espera_cpu_interrupt, NULL, (void*)esperar_multiples_clientes, (void*)"CPU Interrupt");
    pthread_detach(hilo_espera_cpu_interrupt);

    pthread_t hilo_espera_io;
    pthread_create(&hilo_espera_io, NULL, (void*)esperar_multiples_clientes, (void*)"I/O");
    pthread_detach(hilo_espera_io);

    // Hilos para atender módulos
    pthread_t hilo_cpu_dispatch;
    pthread_create(&hilo_cpu_dispatch, NULL, (void*)atender_cpu_kernel_dispatch, NULL);
    pthread_detach(hilo_cpu_dispatch);

    pthread_t hilo_cpu_interrupt;
    pthread_create(&hilo_cpu_interrupt, NULL, (void*)atender_cpu_kernel_interrupt, NULL);
    pthread_detach(hilo_cpu_interrupt);

    escuchar_io_kernel();

    //Atender los mensajes de memoria (como cliente)
    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria, NULL, (void*)atender_memoria_kernel, NULL);
    pthread_detach(hilo_memoria);

    // Esperar "Enter" para iniciar planificación de largo plazo
    char *line = readline("Presione Enter para iniciar la planificacion de largo plazo...\n");
    if (line) {
        free(line);
        pthread_t hilo_planificador_largo_plazo;
        pthread_create(&hilo_planificador_largo_plazo, NULL, planificador_largo_plazo_thread, NULL);
        pthread_detach(hilo_planificador_largo_plazo);

        pthread_t hilo_planificador_corto_plazo;
        pthread_create(&hilo_planificador_corto_plazo, NULL, planificador_corto_plazo_thread, NULL);
        pthread_detach(hilo_planificador_corto_plazo);
    } else {
        log_error(kernel_logger, "Error al leer la entrada del usuario.");
        control_key = false;
    }

    while (control_key) {
        sleep(1); // Mantener el main en ejecución
    }

    // Finalizar Kernel
    liberar_conexion(socket_memoria);
    liberar_conexion(socket_io);
    liberar_conexion(socket_kernel);
    liberar_conexion(socket_kernel_dispatch);
    liberar_conexion(socket_kernel_interrupt);
    config_destroy(kernel_config);
    log_destroy(kernel_logger);
    list_destroy(cola_new);
    list_destroy(cola_ready);
    dictionary_destroy(dispositivos_io_bloqueados);
    list_destroy(cpus_libres);
    list_destroy(cpus_ocupadas);
    dictionary_destroy(dispositivos_io_conectados);

    return EXIT_SUCCESS;
}

