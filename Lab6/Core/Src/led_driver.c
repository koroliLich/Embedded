#include "led_driver.h"
#include "cmsis_os.h"

#define MAX_LEDS 4

extern volatile uint16_t global_brightness;
extern TIM_HandleTypeDef htim4;

static uint8_t ledCount = 0;
static LedSettings_t ledsInitialized[MAX_LEDS];
static LedRuntime_t runtimes[MAX_LEDS];

static inline uint32_t now_ms(void) {
	return xTaskGetTickCount() * portTICK_PERIOD_MS;
}

void LedDriver_Init(LedSettings_t *self, uint8_t count) {
    if (count > MAX_LEDS) count = MAX_LEDS;
    ledCount = count;

    for (uint8_t i = 0; i < count; i++) {
        ledsInitialized[i] = self[i];

        runtimes[i].state = LED_STATE_OFF;
        runtimes[i].output_on = 0;
        __HAL_TIM_SET_COMPARE(&htim4, ledsInitialized[i].tim_channel, 0);
    }
}

void LedDriver_SetState(uint8_t ledIndex, LedState_t newState) {
    if (ledIndex >= ledCount) return;

    LedRuntime_t *r = &runtimes[ledIndex];

    r->state = newState;
    r->last_time_ms = now_ms();

    if (newState == LED_STATE_OFF) {
    	r->output_on = 0;
    	__HAL_TIM_SET_COMPARE(&htim4, ledsInitialized[ledIndex].tim_channel, 0);
    } else {
    	r->output_on = 1;
    	__HAL_TIM_SET_COMPARE(&htim4, ledsInitialized[ledIndex].tim_channel, global_brightness);
    }

    switch (newState) {
        case LED_STATE_BLINK:
            r->on_time_ms = 500; // on 500, off 500
            r->off_time_ms = 500;
            break;
        case LED_STATE_FLASH:
            r->on_time_ms = 100; // on 100, off 900
            r->off_time_ms = 900;
            break;
        default: break;
    }
}

void LedDriver_TimerTask(void) {
    uint32_t t = now_ms();

    uint16_t target_pwm = 0;
    for (uint8_t i = 0; i < ledCount; ++i) {
        LedRuntime_t *r = &runtimes[i];
        target_pwm = 0;

        switch (r->state) {
            case LED_STATE_OFF:
            	target_pwm = 0;
            	break;

            case LED_STATE_ON:
            	target_pwm = global_brightness;
                break;

            case LED_STATE_BLINK:
            case LED_STATE_FLASH:
            {
                uint32_t elapsed = t - r->last_time_ms;

                if (r->output_on) {
                    // should we OFF?
                    if (elapsed >= r->on_time_ms) {
                    	target_pwm = 0;
                    	r->output_on = 0;
                        r->last_time_ms = t;
                        __HAL_TIM_SET_COMPARE(&htim4, ledsInitialized[i].tim_channel, target_pwm);
                    }
                } else {
                	// should we ON?
                    if (elapsed >= r->off_time_ms) {
                    	target_pwm = global_brightness;
                    	r->output_on = 1;
                        r->last_time_ms = t;
                        __HAL_TIM_SET_COMPARE(&htim4, ledsInitialized[i].tim_channel, target_pwm);
                    }
                }
            }
            break;
        }
    }
}
