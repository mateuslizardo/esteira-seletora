#include <avr/interrupt.h>

#include "../include/timer.h"
#include "../include/pid.h"
#include "../include/pwm.h"
#include "../include/adc.h"
#include "../include/speed_sensor.h"
#include "../include/uart.h"
#include "../include/sorter.h"
#include "../include/protocol.h"
#include "../include/twi.h"
#include "../include/lcd.h"
#include "../include/encoder.h"
#include "../include/config.h"

int main(void)
{
    pid_ctrl_t pid;
    float setpoint = CONFIG_RPM_SETPOINT_INICIAL;
    float rpm = 0.0f;

    timer_init();      /* Timer0, tick de 1 ms */
    pwm_init();        /* Timer2 (motor) e Timer1 (servo) */
    adc_init();
    speed_sensor_init();
    uart_init(CONFIG_UART_BAUD);
    sorter_init();
    lcd_init();
    encoder_init();
    pid_init(&pid, CONFIG_PID_KP_INICIAL, CONFIG_PID_KI_INICIAL,
             CONFIG_PID_KD_INICIAL);
    sei();

    for (;;) {
        if (flag_speed_sample) {
            flag_speed_sample = 0;
            speed_sensor_amostra();
        }
        if (flag_pid) {                       /* ligada pelo Timer0 a cada 50 ms */
            flag_pid = 0;
            rpm = speed_sensor_atualiza();
            pwm_motor_set(pid_atualiza(&pid, setpoint, rpm, PID_PERIODO_MS / 1000.0f));
        }
        if (flag_telemetria) {                /* a cada 200 ms */
            flag_telemetria = 0;
            protocol_envia(&pid, rpm, setpoint);
        }
        protocol_recebe(&pid, &setpoint);
        encoder_menu(&pid, &setpoint, rpm);                   /* LCD e encoder */
        sorter_atualiza();                    /* HW-201 + servo */
    }
}