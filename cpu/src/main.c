#include "../include/cpu.h"
#include "math.h"
/**
* @fn    main
* @brief Punto de entrada del programa. Inicializa logs, configuración y conexiones, y luego cierra los recursos.
* @param argc Cantidad de argumentos pasados al programa.
* @param argv Array de argumentos pasados al programa.
* @return Código de salida del programa.
*/
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Falta el identificador de la CPU.\nUso: %s [identificador]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char* cpu_id = argv[1];
    
    inicializar_configCPU();
    t_log* logger = inicializar_logger(cpu_id);
    conexiones(cpu_id, logger);
    cerrar_cpu(logger);
    log_debug(cpu_logger, "Recursos liberados y CPU cerrada.\n");return EXIT_SUCCESS;
}

int cantidad_de_traducciones=0;//CONTADOR PARA VER Q TURNO DE REEMPLAZO ASIGNAR A LA TRADUCCION INICIALMENTE (FIFOS)
int pagina_a_buscar;

///-------------------INICIALIZAR TLB-------------------
typedef struct {
    int numero_pagina;
    int marco;
    time_t tstamp_creado;
    time_t tstamp_ultima_vez_usado;
} TLB;

void iniciar_TLB(void){
    int i;    

    for(i = 0; i < config->entradas_tlb; i++){
        TLB* registro_tlb = malloc(sizeof(TLB));
        registro_tlb->numero_pagina = -1;
        registro_tlb->marco = -1;
        registro_tlb->tstamp_creado = time(NULL);
        registro_tlb->tstamp_ultima_vez_usado = time(NULL);

        list_add(lista_tlb, registro_tlb);
    }
}

int obtener_algoritmo(){
	if(string_equals_ignore_case(config_valores_cpu.reemplazo_tlb,"FIFO")){
		log_info(cpu_logger, "Se elegio algotitmo FIFO \n");
		return FIFO;
	}
	else {
		log_info(cpu_logger, "Se elegio algotitmo LRU \n");
		return LRU;
	}
}

void crear_tlb(){
	tlb=malloc(sizeof(tlb_t));
	tlb->lista=list_create();
	tlb->algoritmo=(algoritmo)obtener_algoritmo();
}

///--------------BUSCAR EN LA TLB-----------------
/*
int buscar_en_la_tlb(int pagina,cpu_logger){
	if(list_any_satisfy(lista_tlb, pagina_se_encuentra_en_tlb(pagina))){

        traduccion_t* traduccion=(traduccion_t*)list_find(tlb->lista,pagina_se_encuentra_en_tlb);
		tlb_hit(traduccion);
		return traduccion->marco;
	}
	else{
		log_info(cpu_logger, "No se encontro la pagina en la TLB \n");
		return -1;
	}
}
*/
TLB* buscar_en_TLB(uint32_t numero_pagina){
    int i;
    TLB* registro_tlb;
    for(i = 0; i < list_size(lista_tlb); i++){
        registro_tlb = list_get(lista_tlb, i);
        if(registro_tlb->numero_pagina == numero_pagina)
            return registro_tlb;
    }
    return NULL; // No se encontró la página en la TLB
}


///SE ENCONTRO LA TRADUCCION EN EL TLB
void tlb_hit(traduccion_t* traduccion){

	for(int i = 0 ; i < list_size(tlb->lista) ;i++){
			traduccion_t* pag = (traduccion_t*) list_get(tlb->lista,i);
			log_info(cpu_logger,"Pagina tlb en la posicion despues de TLB_HIT%d : %d \n",i,pag->pagina);
		}
	switch(tlb->algoritmo){
		case FIFO:
			break;
		case LRU:
			tlb->lista=list_map(tlb->lista,sumar_uno_al_turno_de_reemplazo);
			traduccion->turno_reemplazo=0;
			break;
		default:
			break;
		}
}


///NO SE ENCONTRO EN EL TLB

void tlb_miss(traduccion_t* traduccion){

	for(int i = 0 ; i < list_size(tlb->lista) ;i++){
		traduccion_t* pag = (traduccion_t*) list_get(tlb->lista,i);
		log_info(cpu_logger,"Pagina tlb en la posicion despues de TLB_MISS %d : %d \n",i,pag->pagina);
	}

	if(list_size(tlb->lista)<config_valores_cpu.entradas_tlb){
		agregar_a_tlb_menor_a_entradas(traduccion);
	}
	else{
		switch(tlb->algoritmo){
		case FIFO:
			agregar_a_tlb_fifo(traduccion);
			break;
		case LRU:
			agregar_a_tlb_lru(traduccion);
			break;
		default:
			break;
		}
	}
}

//AGREGA LA TRADUCCION A LA TLB CUANDO SE LE PERMITAN CARGAR MAS, POR LAS ENTRADAS PERMITIDAS (ARCHIVO DE CONFIGURACION)

void agregar_a_tlb_menor_a_entradas(traduccion_t* traduccion){
	switch(tlb->algoritmo){
			case FIFO:
				traduccion->turno_reemplazo=cantidad_de_traducciones;//FIFO USA turno_reemplazo COMO CONTADOR DE TRADUCCIONES, SI ES 0 => PROXIMO A REEMPLAZAR
				cantidad_de_traducciones++;//SE SUMA EL CONTADOR DE TRADUCCIONES DE FIFO QUE SIRVE PARA ASIGNAR TURNOS MIENTRAS list_size(tlb.lista)<config_valores_cpu.entradas_tlb
				list_add(tlb->lista,traduccion);
				break;
			case LRU:
				traduccion->turno_reemplazo=0;//LRU USA turno_reemplazo COMO CONTADOR DE USOS, SI ES IGUAL A LA CANTIDAD MAXIMA DE TRADUCCIONES PERMITIDAS => PROXIMO A REEMPLAZAR
				tlb->lista=list_map(tlb->lista,sumar_uno_al_turno_de_reemplazo);
				list_add(tlb->lista,traduccion);
				break;
			default:
				break;
			}
}

//"AGREGAN" LA TRADUCCION A LA TLB CUANDO NO SE LE PERMITAN CARGAR MAS

void agregar_a_tlb_fifo(traduccion_t* traduccion){
	traduccion_t* a_reemplazar=list_find(tlb->lista,encontrar_fifo);//ENCUENTRA EL QUE SE AGREGO PRIMERO
	log_info(cpu_logger, "pagina reemplazada tlb FIFO %d \n",a_reemplazar->pagina);
	tlb->lista=list_map(tlb->lista,restar_uno_al_turno_de_reemplazo);//LE RESTA 1 A LOS turno_reemplazo DE TODOS LOS DE LA LISTA (EXPLICACION linea 83)
	a_reemplazar->marco=traduccion->marco;//REEMPLAZA EL VALOR DE MARCO
	a_reemplazar->pagina=traduccion->pagina;//REEMPLAZA EL VALOR DE PAGINA
	log_info(cpu_logger, "pagina que se asigno tlb FIFO %d \n",a_reemplazar->pagina);
	a_reemplazar->turno_reemplazo=cantidad_de_traducciones-1;//ASIGNA cantidad_de_traducciones COMO turno_reemplazo  QUE ES IGUAL A
														   //LA CANTIDAD MAXIMA DE TRADUCCIONES PARA QUE SEA EL ULTIMO EN REEMPLAZARSE
}
void agregar_a_tlb_lru(traduccion_t* traduccion){
	traduccion_t* a_reemplazar=(traduccion_t*) list_get_maximum(tlb->lista, (void*)traduccionConMayorEspera);//ENCUENTRA EL QUE LLEVA MAS TIEMPO SIN SER USADO
	log_info(cpu_logger, "pagina reemplazada tlb LRU %d \n",a_reemplazar->pagina);
	tlb->lista=list_map(tlb->lista,sumar_uno_al_turno_de_reemplazo);//LE SUMA 1 A LOS turno_reemplazo DE TODOS LOS DE LA LISTA (EXPLICACION linea 88)
	a_reemplazar->marco=traduccion->marco;//REEMPLAZA EL VALOR DE MARCO
	a_reemplazar->pagina=traduccion->pagina;//REEMPLAZA EL VALOR DE PAGINA
	log_info(cpu_logger, "pagina que se asigno tlb LRU %d \n",a_reemplazar->pagina);
	a_reemplazar->turno_reemplazo=0;//ASIGNA 0 COMO turno_reemplazo QUE REFIERE A QUE SE ACABA DE USAR
}

//------------------FUNCIONES AUXILIARES PARA LOS list_find, list_map Y list_any_satisfy-----------------

traduccion_t* restar_uno_al_turno_de_reemplazo(traduccion_t* trad){
	trad->turno_reemplazo--;
	return trad;
}
traduccion_t* sumar_uno_al_turno_de_reemplazo(traduccion_t* trad){
	trad->turno_reemplazo++;
	return trad;
}
bool encontrar_fifo(traduccion_t* trad){
	return trad->turno_reemplazo==0;
}
void* traduccionConMayorEspera(traduccion_t* trad1, traduccion_t* trad2){
	return trad1->turno_reemplazo > trad2->turno_reemplazo ? trad1 : trad2;
}
bool pagina_se_encuentra_en_tlb(traduccion_t* trad){
	return trad->pagina==pagina_a_buscar;
}
void vaciarTlb(){
	list_clean_and_destroy_elements(tlb->lista,free);
}

//------------------MMU-----------------
//cantidad niveles es una variable global que se inicializa en el config y se usa para saber cuantas tablas de paginas hay




int traducir_dir_logica(int tabla_nivel_1, int direccion_logica, t_log* logger) {
    int nro_pagina = direccion_logica / tam_pagina;
    int desplazamiento = direccion_logica % tam_pagina;
    int tabla_actual = tabla_nivel_1;
    // Multipaginacion: cantidad de niveles de tablas de páginas
    int vec[cantidad_niveles];
    for (int X = 1; X <= cantidad_niveles; X++) {
        int divisor = pow(entradas_tabla, cantidad_niveles - X);
        int vec[X-1] = (nro_pagina / divisor) % entradas_tabla;
    }
    log_info(logger, "Direccion logica: %d", direccion_logica);
    log_info(logger, "Numero de pagina: %d | Desplazamiento: %d", nro_pagina, desplazamiento);
    TLB* verifiTLB=buscar_en_TLB(tam_pagina);
    if(verifiTLB != NULL){ //Existe la pagina en TLB
        verifiTLB->tstamp_ultima_vez_usado =time(NULL);
        // actualizar_tstamp_pagina(verifiTLB);
    }
    else{ //No esta en la TLB
        verifiTLB = malloc(sizeof(TLB));
        result_frame = solicitar_direcciones_memoria(vec, cantidad_niveles);
        verifiTLB->marco = result_frame;
        verifiTLB->numero_pagina = nro_pagina;
        verifiTLB->tstamp_creado = time(NULL);
        verifiTLB->tstamp_ultima_vez_usado =time(NULL);
        actualizar_TLB(verifiTLB);
    }}
    
int solicitar_direcciones_memoria(int vec[],int cantidad_niveles){
        int valoresRetorno[cantidad_niveles];
        t_buffer* buffer_peticion = crear_buffer();
        while(vec != NULL){
            //Primer nivel tabla
            cargar_int_al_buffer(buffer_peticion, vec[0]);
            crear_paquete(buffer_peticion, DIRECC_MEM);
            enviar_paquete(buffer_peticion, socket_memoria);



            vec++;
        }
        
    recv(socket_cpu_memoria, &numero_estructura_recibida, sizeof(uint32_t), 0);
    free(stream);
    return numero_estructura_recibida;
}

//PRIMER ACCESO A MEMORIA

int obtener_segunda_tabla(int primera_tabla, int entrada_tabla_1){
	pedir_tabla_pagina(socket_memoria,primera_tabla,entrada_tabla_1);
	int segunda_tabla = 0;

	recibir_datos(socket_memoria,&segunda_tabla,sizeof(int));
	return segunda_tabla;

	}

//SEGUNDO ACCESO A MEMORIA

int obtener_marco(int segunda_tabla, int entrada_tabla_2){
	int marco;
	pedir_marco(socket_memoria,segunda_tabla,entrada_tabla_2);
	t_list* valores;
	while(1){
			int codigo_op=recibir_operacion_nuevo(socket_memoria);
			switch(codigo_op){
				case MARCO:
					valores = recibir_paquete(socket_memoria);
					marco=*(int*)list_get(valores,0);
					log_info(cpu_logger,"Recibi valor de segunda tabla \n");
					return marco;
					break;
				case -1:
					log_error(cpu_logger, "Fallo la comunicacion. Abortando \n");
					return EXIT_FAILURE;
					break;
				default:
					log_warning(cpu_logger, "Operacion desconocida \n");
					break;
			        }
			}
}

void pedir_marco(int socket,uint32_t tabla,uint32_t entrada){
	t_paquete* paquete=crear_paquete();
	paquete->codigo_operacion=MARCO;
	agregar_a_paquete(paquete,&tabla,sizeof(uint32_t));
	agregar_a_paquete(paquete,&entrada,sizeof(uint32_t));
	enviar_paquete(paquete,socket);
	eliminar_paquete(paquete);
}

void pedir_tabla_pagina(int socket,uint32_t tabla,uint32_t entrada){
	t_paquete* paquete=crear_paquete();
	paquete->codigo_operacion=TABLA;
	agregar_a_paquete(paquete,&tabla,sizeof(uint32_t));
	agregar_a_paquete(paquete,&entrada,sizeof(uint32_t));
	enviar_paquete(paquete,socket);
}