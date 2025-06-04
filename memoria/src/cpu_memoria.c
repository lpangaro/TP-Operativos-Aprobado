#include "../include/cpu_memoria.h"
#include "../include/memoria.h"
#include <math.h>


int manejar_operacion_cpu(op_code_t operacion, int socket) {

    switch (operacion) {
        case CPU_M_HANDSHAKE:
            handle_handshake_cpu(socket);
            break;

        case CPU_M_SOLICITAR_INSTRUCCION:
            handle_solicitar_instruccion(socket);
            break;

        case CPU_M_ACCESO_TABLA_PAGINAS:
            handle_acceso_tabla_paginas(socket); 
            break;
            
        case CPU_M_LEER_MEMORIA:
            handle_leer_memoria(socket); 
            break;

        case CPU_M_ESCRIBIR_MEMORIA:
            handle_escribir_memoria(socket); 
            break;

        case CPU_M_LEER_PAGINA_COMPLETA:
            handle_leer_pagina_completa(socket); 
            break;

        case CPU_M_ESCRIBIR_PAGINA_COMPLETA:
            handle_escribir_pagina_completa(socket); 
            break;

        case CPU_M_ESCRIBIR_PAGINA_MODIFICADA:
            handle_escribir_pagina_completa(socket); 
            break;

        case CPU_M_ELIMINAR_TLB_POR_PROCESO:
            handle_escribir_pagina_completa(socket); 
            break;

        case CPU_M_ELIMINAR_CACHE_POR_PROCESO:
            handle_escribir_pagina_completa(socket); 
            break;

        default:
            log_error(memoria_logger, "Operación CPU desconocida: %d", operacion); break;
    }

    return 1;
}


void handle_handshake_cpu(int socket) {
    // Recibo petición de Kernel
    int desplazamiento = 0;                        
    t_buffer* buffer = recibir_buffer(socket);
    char* msg_handshake = extraer_contenido_del_buffer2(buffer, &desplazamiento);
    
    log_debug(memoria_logger, "Mensaje de Handshake de CPU: %s", msg_handshake);

    // Libero buffers y paquetes
    free(buffer->stream);
    free(buffer);
}



/** Solicitar siguiente instrucción
 * CPU le solicita a Memoria la próxima instrucción a ejecutar.
 * Los parámetros se acceden desde el buffer recibido.
 * 
 * @param pc Program Counter
 * @param pid Process ID
 * 
 * @return Envía a CPU una t_instruccion serializada
*/
void handle_solicitar_instruccion(int socket_cpu) {

    // 1. Recibir mensaje de CPU
    t_buffer *buffer = recibir_buffer(socket_cpu);
    int pc  = extraer_int_del_buffer(buffer);
    int pid = extraer_int_del_buffer(buffer);

    // 2. Buscar la instrucción en la Memoria de Sistema
    t_list* lista_instrucciones = obtener_instrucciones_proceso(pid);

    if(lista_instrucciones == NULL)
        {
            log_info(memoria_logger, "Error al obtener la lista de instrucciones o se acabaron las instrucciones");
            return;
        }
    
    // PENDING tiene que poder mandar un error a CPU por PC fuera de rango
    if(pc < 0 || pc >= list_size(lista_instrucciones)){
        log_error(memoria_logger, "Error: program_counter fuera de rango.");
        return;
    }
    
    t_instruccion* instruccion_enviar = list_get(lista_instrucciones, pc); //Obtiene la instruccion de la psosicion pc
    
    // 3. Enviar respuesta a CPU
    t_buffer* buffer_instruccion = crear_buffer();
    serializar_instruccion(instruccion_enviar, buffer_instruccion); 
    
    t_paquete *paquete = crear_paquete(M_CPU_RESPUESTA_INSTRUCCION, buffer_instruccion); 
    enviar_paquete(paquete, socket_cpu);
    eliminar_buffer(buffer);
}


/** Acceso a tabla de páginas
 * El módulo deberá responder con el número de marco correspondiente.
 * En este evento se deberá tener en cuenta la cantidad de niveles de tablas de páginas accedido,
 * debiendo considerar un acceso (con su respectivo conteo de métricas
 * y retardo de acceso) por cada nivel de tabla de páginas accedido.
 * Los parámetros se acceden desde el buffer recibido.
 * 
 * @param pid Process ID
 * @param nroPag Número de página a buscar
 * @param path_TP el camino a seguir en las tablas de página del proceso
 * 
*/
void handle_acceso_tabla_paginas(int socket){
    // 1. Deserializar buffer para recibir PID, número de página, y camino de tabla de páginas
    // 1.1. Recibir PID y número de página
    t_buffer *buffer_recibido = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer_recibido);
    int nroPag = extraer_int_del_buffer(buffer_recibido);

    // 1.2. Reservar memoria para camino de tabla de páginas (tantos int como niveles)
    int *camino_tabla_paginas = malloc(sizeof(int) * cantidad_niveles());

    // 1.3. Recibir camino de tabla de páginas
    for (int i = 0; i < cantidad_niveles(); i++){
        camino_tabla_paginas[i] = extraer_int_del_buffer(buffer_recibido);
    }

    // 2. Buscar el número de marco
    int nroMarco = obtener_numero_marco(pid, nroPag, camino_tabla_paginas);

    // 3. Armar respuesta para CPU
    char* rta_txt;
    op_code_t rta_code;
    
    if (nroMarco == -1) {
        snprintf(rta_txt, sizeof(rta_txt), "%d", nroMarco); 
        rta_code = M_CPU_RESPUESTA_DIRECCION_FISICA; 
    } else {
        rta_txt  = "ERROR";
        rta_code = M_CPU_RESPUESTA_DIRECCION_FISICA;
    }

    // 4. Enviar respuesta a CPU
    t_buffer* buffer = crear_buffer();
    cargar_string_al_buffer(buffer, (char*) rta_txt);
    t_paquete *paquete = crear_paquete(rta_code, buffer); 
    enviar_paquete(paquete, socket);
}


// PENDING LEER MEMORIA int pid int número de marco int offset int cantidad de bytes a leer
void handle_leer_memoria(int socket){
    t_buffer* buffer = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer);
    uint32_t direccion_logica = (uint32_t)extraer_int_del_buffer(buffer);
    int size = extraer_int_del_buffer(buffer);
    eliminar_buffer(buffer);

    int nro_pagina = direccion_logica / tam_pagina();
    int offset = direccion_logica % tam_pagina();

    int camino_tabla[cantidad_niveles()];
    calcular_camino_tabla(nro_pagina, camino_tabla);
    int nro_frame = obtener_numero_marco(pid, nro_pagina, camino_tabla);

    t_buffer* buffer_rta = crear_buffer();
    if (nro_frame < 0) {
        cargar_string_al_buffer(buffer_rta, "ERROR: Página no presente");
    } else {
        char* valor_leido = malloc(size + 1);
        void* base_memoria = MEMORIA_USUARIO + (nro_frame * tam_pagina()) + offset;
        memcpy(valor_leido, base_memoria, size);
        valor_leido[size] = '\0';
        cargar_string_al_buffer(buffer_rta, valor_leido);
        free(valor_leido);
    }
    t_paquete* paquete = crear_paquete(M_CPU_VALOR_LEIDO, buffer_rta);
    enviar_paquete(paquete, socket);
}

void handle_escribir_memoria(int socket){
    t_buffer* buffer = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer);
    uint32_t direccion_logica = (uint32_t)extraer_int_del_buffer(buffer);
    int size = extraer_int_del_buffer(buffer);
    char* datos = extraer_string_del_buffer(buffer);
    eliminar_buffer(buffer);

    int nro_pagina = direccion_logica / tam_pagina();
    int offset = direccion_logica % tam_pagina();

    int camino_tabla[cantidad_niveles()];
    calcular_camino_tabla(nro_pagina, camino_tabla);
    int nro_frame = obtener_numero_marco(pid, nro_pagina, camino_tabla);

    t_buffer* buffer_rta = crear_buffer();
    if (nro_frame < 0) {
        cargar_string_al_buffer(buffer_rta, "ERROR: Página no presente");
    } else {
        void* base_memoria = MEMORIA_USUARIO + (nro_frame * tam_pagina()) + offset;
        memcpy(base_memoria, datos, size);
        cargar_string_al_buffer(buffer_rta, "Escribí lo que pediste");
    }
    t_paquete* paquete = crear_paquete(M_CPU_CONFIRMACION_ESCRITURA, buffer_rta);
    enviar_paquete(paquete, socket);
    free(datos);
}

void handle_leer_pagina_completa(int socket){
    t_buffer* buffer = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer);
    int nro_pagina = extraer_int_del_buffer(buffer);
    eliminar_buffer(buffer);

    int camino_tabla[cantidad_niveles()];
    calcular_camino_tabla(nro_pagina, camino_tabla);
    int nro_frame = obtener_numero_marco(pid, nro_pagina, camino_tabla);

    t_buffer* buffer_rta = crear_buffer();
    if (nro_frame < 0) {
        cargar_string_al_buffer(buffer_rta, "ERROR: Página no presente");
    } else {
        int tam_pagina_bytes = tam_pagina();
        void* base_memoria = MEMORIA_USUARIO + nro_frame * tam_pagina_bytes;
        cargar_bytes_al_buffer(buffer_rta, base_memoria, tam_pagina_bytes);
    }
    t_paquete* paquete = crear_paquete(M_CPU_PAGINA_COMPLETA, buffer_rta);
    enviar_paquete(paquete, socket);
}

void handle_escribir_pagina_completa(int socket){
    t_buffer* buffer = recibir_buffer(socket);
    int pid = extraer_int_del_buffer(buffer);
    int nro_pagina = extraer_int_del_buffer(buffer);

    int tam_pagina_bytes = tam_pagina();
    void* datos_pagina = malloc(tam_pagina_bytes);
    extraer_bytes_del_buffer(buffer, datos_pagina, tam_pagina_bytes);
    eliminar_buffer(buffer);

    int camino_tabla[cantidad_niveles()];
    calcular_camino_tabla(nro_pagina, camino_tabla);
    int nro_frame = obtener_numero_marco(pid, nro_pagina, camino_tabla);

    t_buffer* buffer_rta = crear_buffer();
    if (nro_frame < 0) {
        cargar_string_al_buffer(buffer_rta, "ERROR: Página no presente");
    } else {
        void* base_memoria = MEMORIA_USUARIO + nro_frame * tam_pagina_bytes;
        memcpy(base_memoria, datos_pagina, tam_pagina_bytes);
        cargar_string_al_buffer(buffer_rta, "Página escrita correctamente");
    }
    t_paquete* paquete = crear_paquete(M_CPU_CONFIRMACION_ESCRITURA, buffer_rta);
    enviar_paquete(paquete, socket);
    free(datos_pagina);
}

void calcular_camino_tabla(int nro_pagina, int* camino_tabla) {
    int niveles = cantidad_niveles();
    int entradas_por_nivel = entradas_por_tabla(); // Debes tener esta función o macro

    for (int nivel = niveles - 1; nivel >= 0; nivel--) {
        camino_tabla[nivel] = nro_pagina % entradas_por_nivel;
        nro_pagina /= entradas_por_nivel;
    }
}

void cargar_bytes_al_buffer(t_buffer* buffer, void* origen, int cantidad) {
    // Aumentar el tamaño del stream del buffer para los nuevos datos
    buffer->stream = realloc(buffer->stream, buffer->size + cantidad);
    memcpy(buffer->stream + buffer->size, origen, cantidad);
    buffer->size += cantidad;
}

void extraer_bytes_del_buffer(t_buffer* buffer, void* destino, int cantidad) {
    static int desplazamiento = 0; // Si usas desplazamiento global, sino pásalo como parámetro
    memcpy(destino, buffer->stream + desplazamiento, cantidad);
    desplazamiento += cantidad;
}