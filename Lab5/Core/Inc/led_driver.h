#ifndef INC_LED_DRIVER_H_
#define INC_LED_DRIVER_H_

#include "main.h"
#include <stdint.h>

typedef enum {
    LED_STATE_OFF = 0,
    LED_STATE_ON,
    LED_STATE_BLINK,
    LED_STATE_FLASH
} LedState_t;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} LedSettings_t;

typedef struct {
    LedState_t state;
    uint8_t output_on;
    uint32_t on_time_ms;
    uint32_t off_time_ms;
    uint32_t last_time_ms;
} LedRuntime_t;

void LedDriver_Init(LedSettings_t *self, uint8_t count);
void LedDriver_SetState(uint8_t ledIndex, LedState_t newState);
void LedDriver_TimerTask(void);

#endif /* INC_LED_DRIVER_H_ */
