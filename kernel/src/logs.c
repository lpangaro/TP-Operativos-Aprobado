#include "../include/logs.h"

void log_syscall_recibida(int pid, char* syscall){
    log_info(kernel_logger, "\x1B[38;2;255;128;0m## PID: %d Solicitó syscall - %s",  pid, syscall);
}

void log_creacion_proceso(int pid){
    log_info(kernel_logger, "## PID: %d Se crea el proceso - Estado: \x1b[34mNEW", pid);
}

void log_cambio_estado(int pid, char* anterior, char* actual){
    log_info(kernel_logger, "# PID: %d Pasa del estado \x1b[34m%s\033[0m al estado \x1b[34m%s", pid, anterior, actual);
}

void log_motivo_bloqueo(int pid, char* dispositivo_io){
    log_info(kernel_logger, "# PID: %d Bloqueado por IO: %s", pid, dispositivo_io);
}

void log_fin_io(int pid){
    log_info(kernel_logger, "# PID: %d finalizó IO y pasa a \x1b[34mREADY", pid);
}

void log_desalojo(int pid, char* algoritmo){
    log_info(kernel_logger, "# PID: %d Desalojado por algoritmo %s", pid, algoritmo);
}

void log_fin_proceso(int pid){
    log_info(kernel_logger, "# PID: %d - Finaliza el proceso", pid);
}


// WIP probar log
void log_metricas_estado(t_pcb* pcb) {
    if (pcb == NULL) {
        log_error(kernel_logger, "Error: PCB nulo en mostrar_metricas_proceso");
        return;
    }

    char* estado_nombres[] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSP_READY", "SUSP_BLOCKED", "EXIT"};
    char* buffer = string_new();

    string_append_with_format(&buffer, "## PID: %d - Métricas de estado:", pcb->PID);

    for (int i = 0; i < NUM_ESTADOS; i++) {
        bool tiene_metricas = false;
        char* segmento = string_new();

        if (pcb->ME[i] > 0) {
            string_append_with_format(&segmento, " %s (%d", estado_nombres[i], pcb->ME[i]);
            tiene_metricas = true;
        }

        if (pcb->MT[i] != NULL) {
            int64_t tiempo = temporal_gettime(pcb->MT[i]);
            if (tiempo > 0) {
                if (!tiene_metricas) {
                    string_append_with_format(&segmento, " %s (", estado_nombres[i]);
                } else {
                    string_append(&segmento, " ");
                }
                string_append_with_format(&segmento, "%ldms", tiempo);
                tiene_metricas = true;
            }
        }

        if (tiene_metricas) {
            string_append(&segmento, ")");
            string_append(&buffer, ",");
            string_append(&buffer, segmento);
        }

        free(segmento);
    }

    log_info(kernel_logger, "%s", buffer);
    free(buffer);
}
