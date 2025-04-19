#include "../include/cpu.h"


int main(int argc, char* argv[]) {

    cpu_logger = log_create("cpu.log", "LOGGER CPU", 1, LOG_LEVEL_INFO);
    if(cpu_logger == NULL) {
        perror("Fallo en CPU logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    cpu_config = config_create("cpu.config");
    if(cpu_config == NULL){
        perror("Fallo en CPU config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }

    // Para las conexiones
    IP_MEMORIA = config_get_string_value(cpu_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(cpu_config, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(cpu_config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH = config_get_string_value(cpu_config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT = config_get_string_value(cpu_config, "PUERTO_KERNEL_INTERRUPT");
    
    // Para otras cositas 
    ENTRADAS_TLB = config_get_int_value(cpu_config, "ENTRADAS_TLB");
    REEMPLAZO_TLB = config_get_string_value(cpu_config, "REEMPLAZO_TLB");
    ENTRADAS_CACHE = config_get_int_value(cpu_config, "ENTRADAS_CACHE");
    REEMPLAZO_CACHE = config_get_string_value(cpu_config, "REEMPLAZO_CACHE");
    RETARDO_CACHE = config_get_int_value(cpu_config, "RETARDO_CACHE");
    LOG_LEVEL = config_get_string_value(cpu_config, "LOG_LEVEL");

    /* CONEXIONES */
    // Conectarse a Memoria
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);

    // Conectarse a Kernel 2 veces
    
    socket_kernel_dispatch = crear_conexion(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    log_info(cpu_logger, "Conectado a KERNEL DISPATCH");
    
    socket_kernel_interrupt = crear_conexion(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);
    log_info(cpu_logger, "Conectado a KERNEL INTERRUPT");
     
    //Atender los mensajes de CPU dispatch
     pthread_t hilo_cpu_dispatch;
     pthread_create(&hilo_cpu_dispatch, NULL, (void*) atender_kernel_cpu_dispatch,NULL);
     pthread_detach(hilo_cpu_dispatch);
     //Atender los mensajes de CPU interrupt
     pthread_t hilo_cpu_interrupt;
     pthread_create(&hilo_cpu_interrupt, NULL, (void*) atender_kernel_cpu_interrupt,NULL);
     pthread_detach(hilo_cpu_interrupt);
     //Atender los mensajes de memoria (como cliente)
     pthread_t hilo_memoria;
     pthread_create(&hilo_memoria, NULL, (void*) atender_memoria_cpu,NULL);
     pthread_join(hilo_memoria, NULL);

    //Liberar memoria
    liberar_conexion(socket_memoria);
    liberar_conexion(socket_kernel_dispatch);
    liberar_conexion(socket_kernel_interrupt);
    config_destroy(cpu_config);
    log_destroy(cpu_logger);

    
    return EXIT_SUCCESS;
}
