#include "../include/kernel_memoria.h"
#include "../include/memoria.h"
#include <math.h>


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


void imprimir_instrucciones() {
    for (int i = 0; i < list_size(lista_instrucciones_globales); i++) {
        t_instrucciones_proceso* proceso = list_get(lista_instrucciones_globales, i);
        printf("PID: %d\n", proceso->pid);

        for (int j = 0; j < list_size(proceso->lista_instrucciones); j++) {
            t_instruccion* instruccion = list_get(proceso->lista_instrucciones, j);

            // Imprimir operación
            char* nombre_operacion = operacion_to_string(instruccion->operacion); // función auxiliar opcional
            printf("  Operación: %s", nombre_operacion);

            // Imprimir parámetros
            if (instruccion->cantidad_parametros > 0) {
                printf(" | Parámetros: ");
                for (int k = 0; k < instruccion->cantidad_parametros; k++) {
                    printf("%s ", instruccion->parametros[k]);
                }
            }
            printf("\n");
            free(nombre_operacion); // Solo si usás strdup en operacion_to_string
        }
        printf("\n");
    }
}


void handle_init_proceso(int socket)
{
    // Recibo mensaje de Kernel
    t_buffer* buffer_in = recibir_buffer(socket);

    char* nombre_archivo = extraer_string_del_buffer(buffer_in);
    char* size_str       = extraer_string_del_buffer(buffer_in); // bytes como string
    int   pid            = extraer_int_del_buffer(buffer_in);

    free(buffer_in->stream);
    free(buffer_in);

    // Convierto el tamaño pedido a entero
    size_t bytes_pedidos = (size_t) strtoul(size_str, NULL, 10);
    free(size_str);

    // Verifico espacio disponible
    char*  rta_txt;
    op_code_t rta_code;

    // Armo respuesta para Kernel
    if (bytes_pedidos <= memoria_disponible()) {
        rta_txt  = "OK";
        rta_code = M_K_INIT_PROCESO_OK;
    } else {
        rta_txt  = "ERROR";
        rta_code = M_K_RESPUESTA_ERROR;
    }

    // Si el pedido de memoria fue exitoso
    if (rta_code == M_K_INIT_PROCESO_OK) {
        // 1 - Crea tabla de páginas para proceso PID
        TABLA_PAGINAS *raiz = crear_tabla_paginas(1);

        // 2 - Agrega la referencia a la tabla de páginas raíz al diccionario PROCESO_TABLAS
        registrarProceso(pid, raiz);

        // 3 - Carga instrucciones a memoria
        leer_instrucciones_desde_archivo(nombre_archivo, pid);

        // 4 - Mapea y asigna frames a las páginas del proceso
        int paginas = (int)ceil((double)bytes_pedidos / tam_pagina());
        for (int i = 0; i < paginas; i++) {
            int frame = reservar_frame_libre(); // Implementá esta función para buscar un frame libre en el bitmap
            mapear_pagina(raiz, i, frame, 1);  // Implementá esta función para recorrer la tabla y asignar el frame a la página i
        }
    }

    // Envío respuesta a Kernel
    t_buffer* buffer_out = crear_buffer();
    cargar_string_al_buffer(buffer_out, (char*) rta_txt);

    t_paquete* paquete = crear_paquete(rta_code, buffer_out);
    enviar_paquete(paquete, socket);
}


// TODO planificador mediano plazo
void handle_suspender_proceso(int socket){
    // ...
}



// TODO planificador mediano plazo
void handle_reanudar_proceso(int socket){
    // ...
}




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
        borrarProceso(pid); // Elimina del diccionario PROCESO_TABLAS
        // Registrar disponibilidad de memoria (opcional: sumar marcos liberados)
        // registrar_disponibilidad_memoria(bytes_liberados); // Si llevás la cuenta
        log_info(memoria_logger, "Proceso PID %d finalizado y memoria liberada.", pid);
    } else {
        log_warning(memoria_logger, "Intento de finalizar proceso inexistente PID %d.", pid);
    }

    // Enviar confirmación a Kernel
    t_buffer* buffer_out = crear_buffer();
    cargar_string_al_buffer(buffer_out, "OK");
    t_paquete* paquete = crear_paquete(M_K_PROCESO_FINALIZADO, buffer_out);
    enviar_paquete(paquete, socket);
}

void handle_memory_dump(int socket){
    // Recibir PID del proceso a dumpear (opcional, según tu protocolo)
    t_buffer* buffer_in = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer_in);
    eliminar_buffer(buffer_in);

    // Loguear el pedido de dump
    log_memory_dump(pid);

    // Buscar la tabla raíz del proceso
    TABLA_PAGINAS* raiz = obtenerTablaRaiz(pid);
    if (raiz == NULL) {
        log_warning(memoria_logger, "No existe el proceso PID %d para memory dump.", pid);
        // Enviar respuesta de error
        t_buffer* buffer_out = crear_buffer();
        cargar_string_al_buffer(buffer_out, "ERROR");
        t_paquete* paquete = crear_paquete(M_K_RESPUESTA_ERROR, buffer_out);
        enviar_paquete(paquete, socket);
        return;
    }

    // Recorrer todas las páginas del proceso y volcar su contenido
    int paginas = PAGINAS_TOTALES_PROCESO; // O la cantidad real del proceso
    int tam_pagina_bytes = tam_pagina();
    for (int nro_pagina = 0; nro_pagina < paginas; nro_pagina++) {
        int camino_tabla[cantidad_niveles()];
        calcular_camino_tabla(nro_pagina, camino_tabla);
        int nro_frame = obtener_numero_marco(pid, nro_pagina, camino_tabla);
        if (nro_frame >= 0) {
            void* base_memoria = MEMORIA_USUARIO + nro_frame * tam_pagina_bytes;
            // Aquí podrías escribir a un archivo, loggear, o enviar por red
            log_info(memoria_logger, "PID %d - Página %d - Frame %d - Contenido (primeros 16 bytes):", pid, nro_pagina, nro_frame);
            char hex[48] = {0};
            for (int i = 0; i < 16 && i < tam_pagina_bytes; i++)
                sprintf(hex + i*3, "%02X ", ((unsigned char*)base_memoria)[i]);
            log_info(memoria_logger, "%s", hex);
        }
    }

    // Enviar confirmación a Kernel
    t_buffer* buffer_out = crear_buffer();
    cargar_string_al_buffer(buffer_out, "DUMP_OK");
    t_paquete* paquete = crear_paquete(M_K_DUMP_FINALIZADO, buffer_out);
    enviar_paquete(paquete, socket);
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
        }
        // Si es hoja y tiene un frame asignado, podrías liberar el frame aquí si llevas un bitmap
        // Ejemplo: liberar_frame(entrada->link.nroFrame);
    }
    free(tabla);
}


void borrarProceso(int pid) {
    char key[16];
    snprintf(key, sizeof(key), "%d", pid);
    dictionary_remove(PROCESO_TABLAS, key);
}

void calcular_camino_tabla(int nro_pagina, int* camino_tabla) {
    int niveles = cantidad_niveles();
    int entradas_por_nivel = entradas_por_tabla(); // Debes tener esta función o macro

    for (int nivel = niveles - 1; nivel >= 0; nivel--) {
        camino_tabla[nivel] = nro_pagina % entradas_por_nivel;
        nro_pagina /= entradas_por_nivel;
    }
}
