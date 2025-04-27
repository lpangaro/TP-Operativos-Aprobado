#include "../include/cpu.h"


int main(int argc, char* argv[]) {

    inicializar_logs();
    inicializar_config();
    leer_config();
    
    conexiones();
    realizar_handshake();

    cerrar_cpu();
    
    return EXIT_SUCCESS;
}
