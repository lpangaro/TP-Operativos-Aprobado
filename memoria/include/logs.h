typedef struct {
    char* accesoTP;
    char* instruccionSolicitada;
    char* SWAP;
    char* memoriaPrincipal;
    char* lecturaMemoria;
    char* escrituraMemoria;
} t_metricas;


// Logs mínimos y obligatorios
void log_conexion_kernel(int fd_socket);
void log_creacion_proceso(int size);
void log_destruccion_proceso(t_metricas metricas);
void log_obtener_instruccion(int pid, int PC, char* instruccion);
void log_escritura_lectura(int pid, char* tipo, char* dirFisica, int size);
void log_memory_dump(int pid);