#include "../include/memoria.h"

int main(int argc, char* argv[]) {

    /* INICIALIZAR MEMORIA */

    inicializar_logger();
    inicializar_config();

    // Iniciar servidor de memoria
    socket_memoria = iniciar_servidor(puerto_escucha(), memoria_logger, "MEMORIA INICIADA COMO SERVIDOR");

    // Esperar conexion de kernel
    socket_kernel = esperar_cliente(socket_memoria, memoria_logger, "Kernel conectado a MEMORIA");

    //Atender los mensajes de CPU
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void*) escuchar_cpu_memoria,NULL);

    //Atender los mensajes de kernel
    pthread_t hilo_kernel;
    pthread_create(&hilo_kernel, NULL, (void*) atender_kernel_memoria,NULL);
    pthread_join(hilo_kernel, NULL);
    
    //Liberar memoria
    liberar_conexion(socket_memoria);
    liberar_conexion(socket_kernel);
    // liberar_conexion(socket_cpu);
    config_destroy(memoria_config);
    log_destroy(memoria_logger);

    return EXIT_SUCCESS;
}

void* escuchar_cpu_memoria() {
    dispositivos_cpu_conectados = dictionary_create();

    while (1) {
        int socket_cpu_nuevo = esperar_cliente(socket_memoria, memoria_logger, "Nuevo CPU conectado a MEMORIA");

        if (socket_cpu_nuevo == -1) {
            log_error(memoria_logger, "Fallo al aceptar una conexión CPU.");
            continue;
        }

        int* socket_ptr = malloc(sizeof(int));
        *socket_ptr = socket_cpu_nuevo;

        pthread_t hilo_cpu;
        pthread_create(&hilo_cpu, NULL, atender_cpu_memoria, socket_ptr);
        pthread_detach(hilo_cpu);

    }
    return NULL;
}