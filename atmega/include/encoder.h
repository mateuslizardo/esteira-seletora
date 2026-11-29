#ifndef ENCODER_H
#define ENCODER_H

#include "pid.h"

void encoder_init(void);
void encoder_menu(pid_ctrl_t *pid);

#endif
