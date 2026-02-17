#ifndef GPIO_INIT_H
#define GPIO_INIT_H

#include "driver/gpio.h"

#define TRIGGER_PIN GPIO_NUM_14
#define VOLT_PIN    GPIO_NUM_2
#define LED_PIN     GPIO_NUM_27
#define SIG_PIN     GPIO_NUM_4
#define AUX_PIN     GPIO_NUM_18

void gpio_init_all(void);

#endif
