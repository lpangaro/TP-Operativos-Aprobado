
#include "../include/memoria.h"


typedef struct {
    char* accesoTP;
    char* instruccionSolicitada;
    char* SWAP;
    char* memoriaPrincipal;
    char* lecturaMemoria;
    char* escrituraMemoria;
} t_metricas;



//Conexión de Kernel
void log_conexion_kernel(int fd_socket){
    log_info(memoria_logger, "## Kernel Conectado - FD del socket: %s", fd_socket);
}


//Creación de Proceso
void log_creacion_proceso(int size){
    log_info(memoria_logger, "## PID: <PID> - Proceso Creado - Tamaño: %d", size);
}


//Destrucción de Proceso
void log_destruccion_proceso(t_metricas metricas){
    log_info(memoria_logger, "## PID: <PID> - Proceso Destruido - Métricas - Acc.T.Pag: %s; Inst.Sol.: %s; SWAP: %s; Mem.Prin.: %s; Lec.Mem.: %s; Esc.Mem.: %s",
    metricas.accesoTP, metricas.instruccionSolicitada, metricas.SWAP, metricas.memoriaPrincipal, metricas.lecturaMemoria, metricas.escrituraMemoria);
}


//Obtener instrucción
void log_obtener_instruccion(int pid, int PC, char* instruccion){
    log_info(memoria_logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, PC, instruccion);
}


//Escritura / lectura en espacio de usuario
// char* tipo: "Escritura" o "Lectura"
void log_escritura_lectura(int pid, char* tipo, char* dirFisica, int size){
    log_info(memoria_logger, "## PID: %d - %s - Dir. Física: %s - Tamaño: %d", pid, tipo, dirFisica, size);
}


//Memory Dump
void log_memory_dump(int pid){
    log_info(memoria_logger, "## PID: %d - Memory Dump solicitado", pid);
}
