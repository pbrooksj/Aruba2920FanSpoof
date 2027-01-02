#include "app.h"
#include <stdint.h>
#include "stm32g0xx_hal.h"
#include "tim.h"

#define PWM_MEASUREMENT_TIMEOUT_MS 5

#define OUT_TIM_TICK_HZ 640000u // 16 MHz / 25
#define OUT_FREQ_MIN_HZ 5u
#define OUT_FREQ_MAX_HZ 483u

typedef struct
{
    TIM_HandleTypeDef *input_timer;
    TIM_HandleTypeDef *output_timer;
    uint32_t duty,  /** in units of 0.01% (i.e in range 0..10000) */
        updated_ms; /** SysTick at which the timer was last updated */
} FanChannel;

// Define Fan Channels
static FanChannel fan_channels[3] = {{&htim1, &htim14, 0, 0},
                                     {&htim2, &htim16, 0, 0},
                                     {&htim3, &htim17, 0, 0}};

/**
 * Update the PWM duty cycle in the FanChannel object, from a timer in PWM input mode which is already running.
 *
 * @param channel Reference to FanChannel object
 */
static void update_pwm_duty(FanChannel *channel)
{
    if (__HAL_TIM_GET_FLAG(channel->input_timer, TIM_FLAG_CC1)) // check for new data
    {
        uint32_t period = HAL_TIM_ReadCapturedValue(channel->input_timer, TIM_CHANNEL_1) + 1;
        uint32_t high_time = HAL_TIM_ReadCapturedValue(channel->input_timer, TIM_CHANNEL_2) + 1;

        channel->duty = (high_time * 10000u) / period;
        channel->updated_ms = HAL_GetTick();
    }
    else if (HAL_GetTick() - channel->updated_ms >= PWM_MEASUREMENT_TIMEOUT_MS) // no new data in a while (likely 0% or 100% duty cycle, or issue somewhere)
    {
        // Fallback to 100%
        channel->duty = 10000;
    }
}

/**
 * Update the corresponding timer to output the correct tacho signal for a fan channel
 *
 *  @param channel Reference to FanChannel object
 */
static void set_fan_output(FanChannel *channel)
{
    // Linear map: 0..10000 -> MIN..MAX, in millihertz
    const uint32_t span_hz = OUT_FREQ_MAX_HZ - OUT_FREQ_MIN_HZ;
    const uint32_t offset_millihz = (channel->duty * span_hz) / (10000 / 1000u);
    const uint32_t freq_millihz = (OUT_FREQ_MIN_HZ * 1000u) + offset_millihz;

    // The pin toggles once per timer cycle, so a timer cycle is half an output period
    const uint32_t half_tick_millihz = (OUT_TIM_TICK_HZ / 2u) * 1000u;
    uint32_t ticks = (half_tick_millihz + freq_millihz / 2u) / freq_millihz; // rounded

    __HAL_TIM_SET_AUTORELOAD(channel->output_timer, ticks - 1);
}

void app_init(void)
{
    // Start measurements on all input timers, without interrupts, and start all output timers.
    int i;
    for (i = 0; i < 3; i++)
    {
        HAL_TIM_IC_Start(fan_channels[i].input_timer, TIM_CHANNEL_1);
        HAL_TIM_IC_Start(fan_channels[i].input_timer, TIM_CHANNEL_2);
        HAL_TIM_OC_Start(fan_channels[i].output_timer, TIM_CHANNEL_1);
    }
}

void app_loop(void)
{
    // Calculate duty cycles for each input, and update corresponding output
    int i;
    for (i = 0; i < 3; i++)
    {
        update_pwm_duty(&fan_channels[i]);
        set_fan_output(&fan_channels[i]);
    }
}