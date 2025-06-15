#include "../include/kernel_memoria.h"
#include "../include/memoria.h"
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <commons/temporal.h>
#include <sys/stat.h>
#include <sys/types.h>


int manejar_operacion_kernel(op_code_t operacion, int socket) {
    log_conexion_kernel(socket);

    switch (operacion) {
        case K_M_INIT_PROCESO:
            handle_init_proceso(socket);
            break;

        case K_M_SUSPENDER_PROCESO:
            handle_suspender_proceso(socket);
            break;

        case K_M_REANUDAR_PROCESO:
            handle_reanudar_proceso(socket);
            break;

        case K_M_FINALIZAR_PROCESO:
            handle_finalizar_proceso(socket);
            break;

        case K_M_MEMORY_DUMP:
            handle_memory_dump(socket);
            break;

        default:
            return -1;
    }

    return 1;
}


char* operacion_to_string(t_operacion op) {
    switch (op) {
        case NOOP: return strdup("NOOP");
        case READ: return strdup("READ");
        case WRITE: return strdup("WRITE");
        case INIT_PROC: return strdup("INIT_PROC");
        case IO: return strdup("I/O");
        case EXIT: return strdup("EXIT");
        default: return strdup("OPERACIÓN DESCONOCIDA");
    }
}

void handle_init_proceso(int socket)
{
    // Recibo mensaje de Kernel
    t_buffer* buffer_in = recibir_buffer(socket);

    char* nombre_archivo = extraer_string_del_buffer(buffer_in);
    int tamanio       = extraer_int_del_buffer(buffer_in); 
    int   pid            = extraer_int_del_buffer(buffer_in);

    // Verifico espacio disponible
    char*  rta_txt = "OK";
    op_code_t rta_code = M_K_INIT_PROCESO_OK;

    char* path = string_new();
    string_append_with_format(&path, "%s%s", path_instrucciones(), nombre_archivo);
    FILE* nuevo_archivo = fopen(path, "r");

    if (tamanio  > memoria_disponible() ) {
        rta_txt  = "Memoria insuficiente";
        rta_code = M_K_RESPUESTA_ERROR;
    } 

    if ( nuevo_archivo == NULL ) {
        free(path);
        rta_txt  = "Archivo no encontrado";
        rta_code = M_K_RESPUESTA_ERROR;
    }

    // Si el pedido de memoria fue exitoso
    if (rta_code == M_K_INIT_PROCESO_OK) {
        // 1 - Crea tabla de páginas para proceso PID
        TABLA_PAGINAS *raiz = crear_tabla_paginas(1);

        // 2 - Agrega la referencia a la tabla de páginas raíz al diccionario PROCESO_TABLAS
        dictionary_put(PROCESO_TABLAS, string_itoa(pid), raiz);

        // 3 - Carga instrucciones a memoria
        leer_instrucciones_desde_archivo(nuevo_archivo, pid, tamanio);

        // 4 - Mapea y asigna frames a las páginas del proceso
        int paginas = tamanio / tam_pagina();
        for (int i = 0; i < paginas; i++) {
            int frame = reservar_frame_libre();
            mapear_pagina(raiz, i, frame, 1);
        }

        // 5 - Creo y cargo las métricas del proceso
        t_metricas* metricas = inicializar_metricas();

        dictionary_put(METRICAS, string_itoa(pid), metricas);
        log_debug(memoria_logger, "AGREGUE METRICAS A DICTIONARY GLOBAL");
        log_destruccion_proceso(pid, metricas);

        free(path);
    }

    // Envío respuesta a Kernel
    t_buffer* buffer_out = crear_buffer();
    cargar_string_al_buffer(buffer_out, (char*) rta_txt);

    t_paquete* paquete = crear_paquete(rta_code, buffer_out);
    enviar_paquete(paquete, socket);
}


/** Finalización de proceso
 * Al ser finalizado un proceso:
 * - Se libera su espacio de memoria.
 * - Se marcan como libres sus entradas en SWAP.
 * - Se genera el log obligatorio con las métricas del proceso.
 * 
 * @param pid Process ID
*/
void handle_finalizar_proceso(int socket){
    // Recibir PID de proceso a finalizar
    t_buffer* buffer_in = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer_in);
    eliminar_buffer(buffer_in);

    // Obtener la tabla raíz del proceso
    TABLA_PAGINAS* raiz = obtenerTablaRaiz(pid);
    if (raiz != NULL) {
        // Liberar marcos y estructuras de tablas de páginas recursivamente
        destruir_tabla_paginas_recursiva(raiz, 1);

        // Log de métricas de proceso
        t_metricas* metricas = dictionary_get(METRICAS, string_itoa(pid));
        log_destruccion_proceso(pid, metricas);
        
    } else {
        log_warning(memoria_logger, "Intento de finalizar proceso inexistente PID %d.", pid);
    }

    // Eliminar proceso de diccionarios
    dictionary_remove(procesos, string_itoa(pid)); // Instrucciones
    dictionary_remove(PROCESO_TABLAS, string_itoa(pid)); // Tablas de páginas
    dictionary_remove(METRICAS, string_itoa(pid)); // Métricas

    // Enviar confirmación a Kernel
    t_buffer* buffer_out = crear_buffer();
    cargar_string_al_buffer(buffer_out, "OK");
    t_paquete* paquete = crear_paquete(M_K_PROCESO_FINALIZADO, buffer_out);
    enviar_paquete(paquete, socket);
}


void handle_memory_dump(int socket){
    // Recibir PID de proceso a dumpear
    t_buffer* buffer_in = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer_in);
    eliminar_buffer(buffer_in);

    log_info(memoria_logger, "Memory dump solicitado para PID %d", pid);

    // Buscar info del proceso en el diccionario global
    char* pid_key = string_itoa(pid);
    t_info_p* info = dictionary_get(procesos, pid_key);
    free(pid_key);

    if (info == NULL) {
        log_error(memoria_logger, "No se pudo hacer dump: Proceso PID %d no encontrado.", pid);
        // Enviar respuesta de error al Kernel
        t_buffer* buffer_out = crear_buffer();
        cargar_string_al_buffer(buffer_out, "DUMP_ERROR");
        t_paquete* paquete = crear_paquete(M_K_DUMP_FINALIZADO, buffer_out);
        enviar_paquete(paquete, socket);
        return;
    }

    // Crear directorio dump si no existe
    struct stat st = {0};
    char* dump_dir = dump_path();
    if (stat(dump_dir, &st) == -1) {
        mkdir(dump_dir, 0777); 
    }

    // Crear archivo dump con timestamp legible
    char* timestamp = temporal_get_string_time("%H:%M:%S:%MS");
    char* filename = string_from_format("%s%d-%s.dmp", dump_dir, pid, timestamp);

    FILE* dump = fopen(filename, "wb");
    if (!dump) {
        log_error(memoria_logger, "No se pudo crear el archivo dump para PID %d.", pid);
        free(filename);
        free(timestamp);
        t_buffer* buffer_out = crear_buffer();
        cargar_string_al_buffer(buffer_out, "DUMP_ERROR");
        t_paquete* paquete = crear_paquete(M_K_DUMP_FINALIZADO, buffer_out);
        enviar_paquete(paquete, socket);
        return;
    }
    free(filename);
    free(timestamp);

    int paginas = info->tamanio / tam_pagina();
    int* camino = malloc(sizeof(int) * cantidad_niveles());

    for (int i = 0; i < paginas; i++) {
        // Calcula el camino para la página i
        for (int nivel = 0; nivel < cantidad_niveles(); nivel++) {
            camino[nivel] = indice_nivel(i, nivel + 1, cantidad_niveles());
        }
        int frame = obtener_numero_marco(pid, camino);
        if (frame >= 0 && frame < CANTIDAD_MARCOS) {
            void* base = MEMORIA_USUARIO + frame * tam_pagina();
            fwrite(base, 1, tam_pagina(), dump);
        } else {
            char vacio[tam_pagina()];
            memset(vacio, 0, tam_pagina());
            fwrite(vacio, 1, tam_pagina(), dump);
        }
    }

    free(camino);
    fclose(dump);

    // Loguear métrica - PENDING CONSULTAR si esto corresponde aca

    log_debug(memoria_logger, "Entra a actualizar metricas desde HANDLE MEMORY DUMP");
    actualizar_metrica(pid, bajadasSWAP, 1);

    // Log obligatorio
    log_memory_dump(pid);

    // Enviar confirmación a Kernel
    t_buffer* buffer_out = crear_buffer();
    cargar_string_al_buffer(buffer_out, "DUMP_OK");
    t_paquete* paquete = crear_paquete(M_K_DUMP_FINALIZADO, buffer_out);
    enviar_paquete(paquete, socket);
}

// TODO planificador mediano plazo
void handle_suspender_proceso(int socket){
    // Recibir PID de proceso a suspender
    t_buffer* buffer_in = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer_in);
    eliminar_buffer(buffer_in);

    // ...

    // Loguear métrica
    log_debug(memoria_logger, "Entra a actualizar metricas desde HANDLE SUSPENDER PROCESO");
    actualizar_metrica(pid, bajadasSWAP, 1);

    // ...
}



// TODO planificador mediano plazo
void handle_reanudar_proceso(int socket){
    // Recibir PID de proceso a reanudar
    t_buffer* buffer_in = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer_in);
    eliminar_buffer(buffer_in);

    // ...

    // Loguear métrica
    log_debug(memoria_logger, "Entra a actualizar metricas desde HANDLE REANUDAR PROCESO");
    actualizar_metrica(pid, subidasMP, 1);

    // ...
}



TABLA_PAGINAS* obtenerTablaRaiz(int pid) {
    char key[16];
    snprintf(key, sizeof(key), "%d", pid);
    return (TABLA_PAGINAS*) dictionary_get(PROCESO_TABLAS, key);
}


// Libera recursivamente la tabla de páginas y sus subniveles
void destruir_tabla_paginas_recursiva(TABLA_PAGINAS* tabla, int nivel) {
    if (!tabla) return;
    int entradas = entradas_por_tabla();
    for (int i = 0; i < entradas; i++) {
        ENTRADA_TP* entrada = &tabla->entradas[i];
        if (entrada->presente && !entrada->es_hoja && entrada->link.sgteTP) {
            destruir_tabla_paginas_recursiva(entrada->link.sgteTP, nivel + 1);
            free(entrada);
        }    
        // Si es hoja y tiene un frame asignado, se libera el frame
        // liberar_frame(entrada->link.nroFrame); esta linea da segmentation fault 
    }

    free(tabla);
}