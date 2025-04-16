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
    
    return 0;
}
