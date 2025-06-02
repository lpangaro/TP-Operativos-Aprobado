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



// handle_solicitar_instruccion NEW
/*---------------------------------------------*
 * AUX – traduce nº de página ➜ nº de frame
 *---------------------------------------------*/
static int frame_de_pagina(TABLA_PAGINAS *raiz, uint32_t nro_pag)
{
    int niveles   = cantidad_niveles();          /* p.e. 2 o 3    */
    int entradas  = entradas_por_tabla();        /* p.e. 4, 8 …   */
    TABLA_PAGINAS *tp = raiz;

    for (int lvl = 1; lvl <= niveles; lvl++) {
        int idx = (nro_pag / (int)pow(entradas, niveles - lvl)) % entradas;

        ENTRADA_TP *e = &tp->entradas[idx];
        if (!e->presente)           /* página aún no cargada → page-fault   */
            return -1;

        if (e->es_hoja)
            return e->link.nroFrame;

        tp = e->link.sgteTP;        /* bajar un nivel                       */
    }
    return -1;                      /* no debería llegar aquí               */
}

/*---------------------------------------------------*
 * AUX – copia la instrucción PC-ésima en un malloc() *
 *---------------------------------------------------*/
static char *buscar_instruccion(TABLA_PAGINAS *raiz,
                                uint32_t          pc,
                                size_t            page_size)
{
    uint32_t pagina  = 0;
    size_t   offset  = 0;
    uint32_t actual  = 0;           /* contador de ‘líneas’ encontradas     */

    size_t   cap     = 128;         /* buffer dinámico para la instrucción  */
    size_t   len     = 0;
    char    *inst    = malloc(cap);
    if (!inst) return NULL;

    while (true) {
        int frame = frame_de_pagina(raiz, pagina);
        if (frame < 0) {            /* page-fault o fin del programa        */
            free(inst);
            return NULL;
        }

        char c = *((char *)MEMORIA_USUARIO + frame * page_size + offset);

        if (actual == pc) {         /* estamos copiando la instrucción PC   */
            if (c == '\n' || c == '\0') {
                inst[len] = '\0';
                return inst;        /* instrucción completa                 */
            }
            if (len + 1 >= cap) {   /* crecer buffer si hace falta          */
                cap *= 2;
                inst = realloc(inst, cap);
                if (!inst) return NULL;
            }
            inst[len++] = c;
        }

        if (c == '\n')              /* pasamos a la siguiente instrucción   */
            actual++;

        /* avanzar un byte en la RAM ‘virtual’ del proceso */
        offset++;
        if (offset == page_size) {
            offset = 0;
            pagina++;
        }

        /* si llegamos a fin de archivo sin hallar PC      */
        if (c == '\0')
            break;
    }

    free(inst);
    return NULL;
}



// REVISAR SEGFAULT
void handle_solicitar_instruccion(int socket_cpu)
{
    t_buffer *buffer = recibir_buffer(socket_cpu);
    int pc  = extraer_int_del_buffer(buffer);
    int pid = extraer_int_del_buffer(buffer);

    /* 1. Obtener tabla raíz del proceso */
    char pid_str[16];
    snprintf(pid_str, sizeof pid_str, "%d", pid);
    TABLA_PAGINAS *raiz = dictionary_get(PROCESO_TABLAS, pid_str);

    if (!raiz) {
        log_error(memoria_logger,
                  "PID %d desconocido – no hay tabla de páginas", pid);
        eliminar_buffer(buffer);
        return;
    }

    /* 2. Buscar la instrucción directamente en la Memoria de Usuario */
    size_t page_size = tam_pagina();

    //instruccion = "INIT_PROC proceso1 128NOOPNOOPWRITE 0 HolaUTNREAD 0 7IO DISCO 10000NOOPDUMP_MEMORYEXIT"
    //lo que genera segfault, TODO: buscar la instruccion correctamente
    char  *instruccion = buscar_instruccion(raiz, pc, page_size);

    if (!instruccion) {
        log_error(memoria_logger,
                  "PC %d fuera de rango o page-fault en PID %d", pc, pid);
        eliminar_buffer(buffer);
        return;
    }

    /* 3. Serializar y enviar al CPU */
    t_buffer *buf_inst = crear_buffer();
    serializar_instruccion(instruccion, buf_inst); 

    t_paquete *paq = crear_paquete(M_CPU_RESPUESTA_INSTRUCCION, buf_inst);
    enviar_paquete(paq, socket_cpu);

    /* 4. Limpieza */
    free(instruccion);
    eliminar_buffer(buffer);
}



/* OLD 
void handle_solicitar_instruccion(int socket_cpu){
    t_buffer* buffer = recibir_buffer(socket_cpu); //buffer tiene pid y pc
    
    int pc = extraer_int_del_buffer(buffer);
    int pid = extraer_int_del_buffer(buffer);
    
    t_list* lista_instrucciones = obtener_instrucciones_proceso(pid);
    
    if(lista_instrucciones == NULL)
    {
        log_info(memoria_logger,"Error al obtener la lista de instrucciones o se acabaron las instrucciones");
        return;
    }
    
    if(pc < 0 || pc >= list_size(lista_instrucciones)){
        log_error(memoria_logger, "Error: program_counter fuera de rango.");
        return;
    }
    
    t_instruccion* instruccion_enviar = list_get(lista_instrucciones, pc); //Obtiene la instruccion de la psosicion pc
        
    t_buffer* buffer_instruccion = crear_buffer();
    serializar_instruccion(instruccion_enviar, buffer_instruccion); 
    
    t_paquete *paquete = crear_paquete(M_CPU_RESPUESTA_INSTRUCCION, buffer_instruccion); 
    enviar_paquete(paquete, socket_cpu);
    eliminar_buffer(buffer);
    
    // free(lista_instrucciones);
}
 */


void handle_acceso_tabla_paginas(int socket){
    // ...
}

// UPDATE 15-05
void handle_leer_memoria(int socket){

    // Recibo mensaje de CPU 
    t_buffer* buffer = recibir_buffer(socket);
    char* direccion = extraer_string_del_buffer(buffer);
    char* size = extraer_string_del_buffer(buffer);

    eliminar_buffer(buffer);

    // PENDIENTE LEER

    // Devuelvo lo que leí
    t_buffer* buffer_rta = crear_buffer();
    cargar_string_al_buffer(buffer_rta, "Te devuelvo lo leido");
    t_paquete* paquete = crear_paquete(M_CPU_VALOR_LEIDO, buffer_rta);
    enviar_paquete(paquete, socket);

}

// UPDATE 15-05
void handle_escribir_memoria(int socket){

    // Recibo mensaje de CPU 
    t_buffer* buffer = recibir_buffer(socket);
    char* direccion = extraer_string_del_buffer(buffer);
    char* datos = extraer_string_del_buffer(buffer);

    eliminar_buffer(buffer);
    
    // PENDIENTE ESCRIBIR

    // Envio confirmación a CPU de que escribí
    t_buffer* buffer_rta = crear_buffer();
    cargar_string_al_buffer(buffer_rta, "Escribí lo que pediste");
    t_paquete* paquete = crear_paquete(M_CPU_CONFIRMACION_ESCRITURA, buffer_rta);
    enviar_paquete(paquete, socket);

            
}

void handle_leer_pagina_completa(int socket){
    // ...
}

void handle_escribir_pagina_completa(int socket){
    // ...
}




/* 
void* escuchar_cpu_memoria() {
    dispositivos_cpu_conectados = dictionary_create();

    while (1) {
        int socket_cpu_nuevo = esperar_cliente(socket_memoria, memoria_logger, "Nuevo CPU conectado a MEMORIA");

        if (socket_cpu_nuevo == -1) {
            log_error(memoria_logger, "Fallo al aceptar una conexión CPU.");
            continue;
        }

        int* socket_ptr = malloc(sizeof(int));
        *socket_ptr = socket_cpu_nuevo;

        pthread_t hilo_cpu;
        pthread_create(&hilo_cpu, NULL, atender_cpu_memoria, socket_ptr);
        pthread_detach(hilo_cpu);

    }
    return NULL;
}
 */


// void enviar_peticion_cpu(int socket_cpu_cliente, int pid, int tiempo) {

//     t_buffer* buffer = crear_buffer();

//     cargar_int_al_buffer(buffer, pid);
//     cargar_int_al_buffer(buffer, tiempo);

//     t_paquete* paquete = crear_paquete(PAQUETE, buffer);

//     enviar_paquete(paquete, socket_cpu_cliente);

// }

// void simular_peticion_cpu(char* dispositivo) {
//     if (dictionary_has_key(dispositivos_cpu_conectados, dispositivo)) {

//         int socket_cpu_cliente = (intptr_t)dictionary_get(dispositivos_cpu_conectados, dispositivo);

//         enviar_peticion_cpu(socket_cpu_cliente, 100, 2000);

//     } else {
//         log_error(memoria_logger, "Intento de I/O en dispositivo inexistente: %s", dispositivo);
//     }
// }



/* 

void* atender_cpu_memoria(void* arg){
	bool control_key = 1;
	while (control_key) {
			int socket_cpu = *((int*)arg);

			int cod_op = recibir_operacion(socket_cpu);

			switch (cod_op) {

			case HANDSHAKE:
				// Recibo nombre interfaz mediante handshake       
				t_buffer* buffer = recibir_buffer(socket_cpu);
				char* nombre_dispositivo = extraer_string_del_buffer(buffer);

				log_info(memoria_logger, "Dispositivo CPU conectado: %s", nombre_dispositivo);

				// Lo guardo en el diccionario de interfaces CPU
				dictionary_put(dispositivos_cpu_conectados, nombre_dispositivo, (void*)(intptr_t)socket_cpu);

				eliminar_buffer(buffer);
				free(nombre_dispositivo);

				break;
			case PEDIR_INSTRUCCION:
				buffer = recibir_buffer(socket_cpu);
				//buffer contiene pc y pid
				enviar_instruccion(&socket_cpu, buffer); // Deserializa y envia la instruccion

			case PAQUETE: // TODO: creo que no se usa

				t_buffer* respuesta_buffer = recibir_buffer(socket_memoria);
				int pid = extraer_int_del_buffer(respuesta_buffer);
				char* nombre_interfaz = extraer_string_del_buffer(respuesta_buffer);

				if(dictionary_has_key(dispositivos_cpu_conectados, nombre_interfaz)){
					
					log_info(memoria_logger, "## (%d) finalizó CPU en %s y pasa a READY", pid, nombre_interfaz);

					eliminar_buffer(respuesta_buffer); 
				}
			
				break;
			case -1:
				log_error(memoria_logger, "El CPU se desconecto. Terminando servidor");
				control_key = 0;
				break;
			default:
				log_warning(memoria_logger,"Operacion desconocida de CPU.");
				break;
		}
	}

    return NULL;	
}
 */







// ---------------------------------------------------- LO DE ABAJO NO SE USA ----------------------------------------------------


t_operacion obtener_operacion_cpu(const char *operacion) {
    if (strcmp(operacion, "NOOP") == 0) {
        return NOOP;
    }
    if (strcmp(operacion, "READ") == 0) {
        return READ;
    }
    if (strcmp(operacion, "WRITE") == 0) {
        return WRITE;
    }
    if (strcmp(operacion, "GOTO") == 0) {
        return GOTO;
    }
    if (strcmp(operacion, "IO") == 0) {
        return IO;
    }
    if (strcmp(operacion, "INIT_PROC") == 0) {
        return INIT_PROC;
    }
    if (strcmp(operacion, "DUMP_MEMORY") == 0) {
        return DUMP_MEMORY;
    }
    if (strcmp(operacion, "EXIT") == 0) {
        return EXIT;
    }
    return ACAROMPE;
}

int get_cant_parametros(t_operacion identificador)
{
    int cant_parametros = 0;
    switch (identificador)
    {
        case NOOP: case DUMP_MEMORY: case EXIT:
            return 0;
        break;

         case GOTO: 
            return cant_parametros = 1;
        break;
 
        case READ: case WRITE: case IO: case INIT_PROC:
            return cant_parametros = 2;
            break;
        default:
            log_error(memoria_logger, "Error: Operacion no reconocida.");
            return -1;
            break;
    }
}





t_list* obtener_instrucciones_proceso(int pid_enviado)
{
    for(int i = 0; i < list_size(lista_instrucciones_globales); i++)
    {
        t_instrucciones_proceso* instrucciones_proceso = list_get(lista_instrucciones_globales, i);
        if(instrucciones_proceso->pid == pid_enviado)
        {
            return instrucciones_proceso->lista_instrucciones;
        }
    }
    return NULL;
}


// el buffer tiene que tener el PID y el PC
// cambiar nombre por enviar_pid_pc
/*
void enviar_instruccion(int *socket_cpu, t_buffer *buffer) // de MEMORIA a CPU
{   
    
    int pc = extraer_int_del_buffer(buffer);
    int pid = extraer_int_del_buffer(buffer);
    
    t_list* lista_instrucciones = obtener_instrucciones_proceso(pid);
    
    if(lista_instrucciones == NULL)
    {
        log_info(memoria_logger,"Error al obtener la lista de instrucciones o se acabaron las instrucciones");
        return;
    }
    
    if(pc < 0 || pc >= list_size(lista_instrucciones)){
        log_error(memoria_logger, "Error: program_counter fuera de rango.");
        return;
    }
    
    t_instruccion* instruccion_enviar = list_get(lista_instrucciones, pc);
    
    
    // Obtiene la instrucción en la posición pc
    
    t_buffer* buffer_instruccion = crear_buffer();
    serializar_instruccion(instruccion_enviar, buffer_instruccion); //le podriamos pasar el pid y pc para que lo serialice tambiemn
    
    t_paquete *paquete = crear_paquete(M_CPU_RESPUESTA_INSTRUCCION, buffer_instruccion); 
    enviar_paquete(paquete, *socket_cpu);
    free(instruccion_enviar);

}
*/
