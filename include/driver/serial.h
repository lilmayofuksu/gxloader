#ifndef SERIAL_H
#define SERIAL_H

void uart_init(int baudrate, int port);
void uart_init_port(int baudrate, int port);
void uart_putc(int ch, int port);
char *uart_gets(char *str, int maxlen, int flag);
char *uart_getcmd(char *str);
int uart_getc(int port);
int uart_try_getc(char *c, int port);

#endif
