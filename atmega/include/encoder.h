#ifndef ENCODER_H
#define ENCODER_H

#include "pid.h"

/* Configura os sinais do encoder e suas interrupcoes. */
void encoder_init(void);
/* Atualiza o menu do LCD e permite navegar ou editar os ganhos PID. */
void encoder_menu(pid_ctrl_t *pid);

#endif
