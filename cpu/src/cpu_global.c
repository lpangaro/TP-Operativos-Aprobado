#include "cpu.h"

t_log* cpu_logger = NULL;
t_config* cpu_config = NULL;

char* IP_MEMORIA = NULL;
char* PUERTO_MEMORIA = NULL;
char* IP_KERNEL = NULL;
char* PUERTO_KERNEL_DISPATCH = NULL;
char* PUERTO_KERNEL_INTERRUPT = NULL;

int ENTRADAS_TLB = 0;
char* REEMPLAZO_TLB = NULL;
int ENTRADAS_CACHE = 0;
char* REEMPLAZO_CACHE = NULL;
int RETARDO_CACHE = 0;
char* LOG_LEVEL = NULL;

int socket_cpu = -1;
int socket_memoria = -1;
int socket_kernel_dispatch = -1;
int socket_kernel_interrupt = -1;

bool control_key = 1;