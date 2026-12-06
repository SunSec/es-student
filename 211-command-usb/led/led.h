#pragma once

#include "pico/stdlib.h"

void led_init(void);
void led_set(bool on);
void led_toggle(void);
bool led_is_on(void);

/* номер вывода светодиода — наружу выдаётся ответ, а не константа */
uint led_pin(void);