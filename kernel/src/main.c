#include "../include/kernel.h"


int main(int argc, char* argv[]) {

    kernel_logger = log_create("kernel.log", "LOGGER KERNEL", 1, LOG_LEVEL_INFO);
    if(kernel_logger == NULL) {
        perror("Fallo en KERNEL logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    kernel_config = config_create("../kernel.config");
    if(kernel_config == NULL){
        perror("Fallo en KERNEL config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    IP_MEMORIA = config_get_string_value(kernel_config, IP_MEMORIA);
    return 0;
}
