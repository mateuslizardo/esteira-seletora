#include "include/timer.h"
#include "include/pid.h"
#include "include/pwm.h"
#include "include/adc.h"
#include "include/uart.h"
#include "include/sorter.h"
#include "include/protocol.h"
#include "include/twi.h"
#include "include/lcd.h"
#include "include/encoder.h"
#include "include/config.h"

int main(void)
{
    pid_ctrl_t pid;
    float setpoint = 0.0f, rpm = 0.0f;

    timer_init();      /* Timer0, tick de 1 ms */
    pwm_init();        /* Timer2 (motor) e Timer1 (servo) */
    adc_init();
    uart_init(CONFIG_UART_BAUD);
    sorter_init();
    lcd_init();
    encoder_init();
    pid_init(&pid, 1.0f, 0.1f, 0.0f);
    sei();

    for (;;) {
        if (flag_pid) {                       /* ligada pelo Timer0 a cada 50 ms */
            flag_pid = 0;
            rpm = rpm_medido();               /* pulsos da INT1 */
            pwm_motor_set(pid_atualiza(&pid, setpoint, rpm, PID_PERIODO_MS / 1000.0f));
        }
        if (flag_telemetria) {                /* a cada 200 ms */
            flag_telemetria = 0;
            protocol_envia(&pid, rpm, setpoint);
        }
        protocol_recebe(&pid);                /* trata SET,kp,ki,kd vindo do ESP8266 */
        encoder_menu(&pid);                   /* LCD e encoder */
        sorter_atualiza();                    /* INT0 + LDR + servo */
    }
}