#ifndef SERIAL_H
#define SERIAL_H

void uart_init(void);
void uart_init_port(int baudrate);
void uart_putc(int ch);
char *uart_gets(char *str, int maxlen, int flag);
char *uart_getcmd(char *str);
void uart_reset(void);
int uart_getc(void);
int uart_try_getc(char *c);

#endif
