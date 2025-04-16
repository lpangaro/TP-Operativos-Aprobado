#include "../include/cpu.h"


int main(int argc, char* argv[]) {

    cpu_logger = log_create("cpu.log", "LOGGER CPU", 1, LOG_LEVEL_INFO);
    if(cpu_logger == NULL) {
        perror("Fallo en CPU logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    cpu_config = config_create("../cpu.config");
    if(cpu_config == NULL){
        perror("Fallo en CPU config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }

    // Para las conexiones
    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_int_value(kernel_config, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(kernel_config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH = config_get_int_value(kernel_config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT = config_get_int_value(kernel_config, "PUERTO_KERNEL_INTERRUPT");
    
    // Para otras cositas 
    ENTRADAS_TLB = config_get_int_value(kernel_config, "ENTRADAS_TLB");
    REEMPLAZO_TLB = config_get_string_value(kernel_config, "REEMPLAZO_TLB");
    ENTRADAS_CACHE = config_get_int_value(kernel_config, "ENTRADAS_CACHE");
    REEMPLAZO_CACHE = config_get_string_value(kernel_config, "REEMPLAZO_CACHE");
    RETARDO_CACHE = config_get_int_value(kernel_config, "RETARDO_CACHE");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");
    
    return 0;
}
