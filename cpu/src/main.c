#include "../include/cpu.h"


int main(int argc, char* argv[]) {

    if (argc < 2) {
        printf("Falta el identificador de la CPU.\nUso: %s [identificador]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char* cpu_id = argv[1];

    inicializar_logs();
    inicializar_config();
    leer_config();
    
    conexiones(cpu_id);
    realizar_handshake();

    cerrar_cpu();
    
    return EXIT_SUCCESS;
}
