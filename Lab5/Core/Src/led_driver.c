#include "led_driver.h"
#include "FreeRTOS.h"

#define MAX_LEDS 4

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
        HAL_GPIO_WritePin(ledsInitialized[i].port, ledsInitialized[i].pin, GPIO_PIN_RESET);
    }
}

void LedDriver_SetState(uint8_t ledIndex, LedState_t newState) {
    if (ledIndex >= ledCount) return;

    LedRuntime_t *r = &runtimes[ledIndex];

    r->state = newState;
    r->last_time_ms = now_ms();

    if (newState == LED_STATE_OFF) {
    	r->output_on = 0;
    	HAL_GPIO_WritePin(ledsInitialized[ledIndex].port, ledsInitialized[ledIndex].pin, GPIO_PIN_RESET);
    } else {
    	r->output_on = 1;
    	HAL_GPIO_WritePin(ledsInitialized[ledIndex].port, ledsInitialized[ledIndex].pin, GPIO_PIN_SET);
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

    for (uint8_t i = 0; i < ledCount; ++i) {
        LedRuntime_t *r = &runtimes[i];

        switch (r->state) {
            case LED_STATE_OFF:
                HAL_GPIO_WritePin(ledsInitialized[i].port, ledsInitialized[i].pin, GPIO_PIN_RESET);
                break;

            case LED_STATE_ON:
                HAL_GPIO_WritePin(ledsInitialized[i].port, ledsInitialized[i].pin, GPIO_PIN_SET);
                break;

            case LED_STATE_BLINK:
            case LED_STATE_FLASH:
            {
                uint32_t elapsed = t - r->last_time_ms;

                if (r->output_on) {
                    // should we OFF?
                    if (elapsed >= r->on_time_ms) {
                        HAL_GPIO_WritePin(ledsInitialized[i].port, ledsInitialized[i].pin, GPIO_PIN_RESET);
                        r->output_on = 0;
                        r->last_time_ms = t;
                    }
                } else {
                	// should we ON?
                    if (elapsed >= r->off_time_ms) {
                        HAL_GPIO_WritePin(ledsInitialized[i].port, ledsInitialized[i].pin, GPIO_PIN_SET);
                        r->output_on = 1;
                        r->last_time_ms = t;
                    }
                }
            }
            break;
        }
    }
}
