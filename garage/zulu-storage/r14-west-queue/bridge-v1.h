#ifndef R14_BRIDGE_H
#define R14_BRIDGE_H
void r14_init(void);
void r14_service(void);
int r14_ready(void);
int r14_consume(unsigned n);
#endif
