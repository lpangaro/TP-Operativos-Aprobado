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

    cerrar_cpu();
    
    return EXIT_SUCCESS;
}

t_instruccion *fetch(int pid, int pc)
{
    char* mensaje = string_from_format("## PID: %d - FETCH - Program Counter: %d",pid,pc);
	log_info(cpu_logger, "%s", mensaje);
    free(mensaje);
    t_instruccion *instruccion = solicitar_instruccion_a_memoria(pc, pid);
    
    return instruccion;
}

t_instruccion *solicitar_instruccion_a_memoria(int pc,int pid)
{   
    //Solicito instruccion
    //t_instruccion operacion;
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    cargar_int_al_buffer(buffer, pc);
	t_paquete* paquete=crear_paquete(PAQUETE,buffer);
	enviar_paquete(paquete,socket_memoria);
    eliminar_paquete(paquete);
    eliminar_buffer(buffer);
    //codigo_operacion cod_op = recibir_operacion(conexion_memoria);
   // op_code cod_op = recibir_operacion(socket_memoria);
    t_buffer *buffer = crear_buffer();
    buffer->stream = recibir_buffer(socket_memoria);
    t_instruccion *instruccion = deserializar_instruccion_solicitada(buffer); //buffer: PID | PC | WRITE 0 EJEMPLO_DE_ENUNCIADO
    liberar_buffer(buffer);
    return instruccion;
}

t_instruccion *deserializar_instruccion_solicitada(t_buffer *buffer)
{   
    int desplazamiento = 0;

    t_instruccion *instruccion_deserializada = malloc(sizeof(t_instruccion));

    memcpy(&(instruccion_deserializada->operacion), buffer->stream + desplazamiento, sizeof(codigo_operacion));
    desplazamiento += sizeof(codigo_operacion);

    memcpy(&(instruccion_deserializada->cantidad_parametros), buffer->stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

 
    instruccion_deserializada->parametros = malloc(instruccion_deserializada->cantidad_parametros * sizeof(char*));
    for (int i = 0; i < instruccion_deserializada->cantidad_parametros; i++)
    {
        int len;
        memcpy(&len, buffer->stream + desplazamiento, sizeof(int)); //el largo del siguiente string
        desplazamiento += sizeof(int);
        
        instruccion_deserializada->parametros[i] = malloc(len); //pido memoria para ese espacio
        memcpy(instruccion_deserializada->parametros[i], buffer->stream + desplazamiento, len);//copio el parametro
        desplazamiento += len;
    }

    return instruccion_deserializada;
}



void decode_and_execute() {
    //pthread_mutex_lock(&mutexInstruccion);

    int operacion = instruccion->operacion;
    
    int operando1 = instruccion->operando1;
    int operando2 = instruccion->operando2;
    //pthread_mutex_unlock(&mutexInstruccion);

    int *registroOrigen, *registroDestino;
    char *recurso;

    // Uso de un switch para manejar los comandos
    int cod_op = recibir_operacion(socket_cpu_dispatch);
    recibir_operacion(operacion); //recibe desde memoria la siente linea
    switch (operacion) { 
        case NOOP: {
            registroDestino = obtener_registro((char *)list_get(parametros, 0));
            int valor = (int)strtol(list_get(parametros, 1), (char **)NULL, 10);
            set(registroDestino, valor);
            break;
        }
        case READ: {
            registroDestino = obtener_registro((char *)list_get(parametros, 0));
            registroOrigen = obtener_registro((char *)list_get(parametros, 1));
            sum(registroDestino, registroOrigen);
            break;
        }
        case WRITE: {
            registroDestino = obtener_registro((char *)list_get(parametros, 0));
            registroOrigen = obtener_registro((char *)list_get(parametros, 1));
            sub(registroDestino, registroOrigen);
            break;
        }
        case GOTO: {
            registroOrigen = obtener_registro((char *)list_get(parametros, 0));
            uint32_t jnzPC = (uint32_t)strtol(list_get(parametros, 1), NULL, 10);
            jnz(registroOrigen, jnzPC);
            break;
        
        default: {
            log_error(cpu_logger, "Comando desconocido: %s", comando);
            break;
        }
    }

    pthread_mutex_lock(&mutexInstruccion);
    list_clean_and_destroy_elements(instruccion->parametros, (void *)liberar_memoria);
    pthread_mutex_unlock(&mutexInstruccion);
}}

void decode_and_execute(){
	pthread_mutex_lock(&mutexInstruccion);
	t_list * parametros=instruccion->parametros;
	char* comando = instruccion->comando;
	pthread_mutex_unlock(&mutexInstruccion);
	uint32_t *registroOrigen, *registroDestino;
	char*recurso;
	//obtengo parametros
	/*executo funcion, talvez es mejor que la funcion reciba un int y esto este dentro de un switch en el que adentro
	revisemos las variables que haya que utilizar*/
	if(!strcasecmp(comando, "SET")){
		registroDestino=obtener_registro((char*)list_get(parametros,0));
		int valor = (int)strtol(list_get(parametros,1), (char **)NULL, 10);
		set(registroDestino,valor);
	}
	if(!strcasecmp(comando, "SUM")){
		registroDestino = obtener_registro((char*)list_get(parametros,0));
		registroOrigen =  obtener_registro((char*)list_get(parametros,1));
		sum(registroDestino,registroOrigen);
	}
	if(!strcasecmp(comando, "SUB")){
		registroDestino = obtener_registro((char*)list_get(parametros,0));
		registroOrigen =  obtener_registro((char*)list_get(parametros,1));
		sub(registroDestino,registroOrigen);
	//	debug(string_itoa(*registroDestino));
	}
	if(!strcasecmp(comando,"JNZ")){
		registroOrigen = obtener_registro((char*)list_get(parametros,0));
		uint32_t jnzPC=(uint32_t)strtol(list_get(parametros,1),NULL,10);
		jnz(registroOrigen,jnzPC);
	}
	if(!strcasecmp(comando,"SLEEP")){
		uint32_t tiempo=(uint32_t)strtol(list_get(parametros,0),NULL,10);
		sleep_proceso(tiempo);
	}
	if(!strcasecmp(comando,"WAIT")){
		recurso=list_get(parametros,0);
		wait_recurso(recurso);
	}
	if(!strcasecmp(comando,"SIGNAL")){
		recurso=list_get(parametros,0);
		signal_recurso(recurso);
	}
	if(!strcasecmp(comando,"MOV_IN")){
		registroOrigen =  obtener_registro((char*)list_get(parametros,0));
		uint32_t direccionLogica =(uint32_t)strtol(list_get(parametros,1),NULL,10);
		mov_in(registroOrigen,&direccionLogica);
	}
	if (!strcasecmp(comando, "MOV_OUT")) {
		registroDestino =  obtener_registro((char*)list_get(parametros,1));
		uint32_t direccionLogica =(uint32_t)strtol(list_get(parametros,0),NULL,10);
	    mov_out(&direccionLogica,registroDestino);
	}
	if (!strcasecmp(comando, "F_OPEN")) {
	    f_open((char*)list_get(parametros,0), (char*)list_get(parametros,1));
	}
	if (!strcasecmp(comando, "F_CLOSE")) {
	    f_close((char*)list_get(parametros,0));
	}
	if (!strcasecmp(comando, "F_SEEK")) {
	    f_seek((char*)list_get(parametros,0),((uint32_t)strtol(list_get(parametros,1),NULL,10)));
	}
	if (!strcasecmp(comando, "F_READ")) {
	    f_read((char*)list_get(parametros,0), ((uint32_t)strtol(list_get(parametros,1),NULL,10)));
	}
	if (!strcasecmp(comando, "F_WRITE")) {
	    f_write((char*)list_get(parametros,0), ((uint32_t)strtol(list_get(parametros,1),NULL,10)));
	}
	if (!strcasecmp(comando, "F_TRUNCATE")) {
	    f_truncate((char*)list_get(parametros,0), ((uint32_t)strtol(list_get(parametros,1),NULL,10)));
	}
	if(!strcasecmp(comando, "EXIT")){
		exit_i();
	}
	pthread_mutex_lock(&mutexInstruccion);
	list_clean_and_destroy_elements(instruccion->parametros,(void*)liberar_memoria);
	pthread_mutex_unlock(&mutexInstruccion);
	//	Instrucción Ejecutada: “PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>”.
}