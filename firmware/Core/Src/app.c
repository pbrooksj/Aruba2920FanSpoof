#include <stdint.h>

#include "app.h"

/**
 * A blocking single measurement of a PWM duty cycle, from a timer in PWM input mode.
 *
 * @return The duty cycle, represented between 0 and UINT32_MAX
 */
static uint32_t measurement_pwm_duty(void)
{
    // TODO
}

void app_init(void);
void app_loop(void);