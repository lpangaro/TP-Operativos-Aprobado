#ifndef IO_KERNEL_H_
#define IO_KERNEL_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>

void registrar_io_conectado(char* nombre_io, int socket_io_cliente);
bool existe_dispositivo_io(char* dispositivo);
void* atender_io_kernel(void* arg);

#endif // IO_KERNEL_H_
