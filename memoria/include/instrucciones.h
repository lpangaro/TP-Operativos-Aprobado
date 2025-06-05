
extern t_list * lista_instrucciones_globales;

typedef struct {
    t_list* lista_instrucciones;
    int pid;
}t_instrucciones_proceso;





t_operacion obtener_operacion_cpu(const char *);
void leer_instrucciones_desde_archivo(char *nombre_archivo, int pid_asociado);
t_list *obtener_instrucciones_proceso(int pid);
void serializar_instruccion(t_instruccion *instruccion, t_buffer *buffer);
void enviar_instruccion(int *socket_cpu, t_buffer *buffer);

int get_cant_parametros(t_operacion); 
