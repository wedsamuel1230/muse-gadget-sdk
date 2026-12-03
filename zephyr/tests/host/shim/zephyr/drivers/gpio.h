/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/* Host shim: no devicetree; sw0 is a gpio-keys key whose level the test
 * sets (host_sw0_level: 1 down, 0 up; host_sw0_rc: a failed read), and led0 an output whose writes the
 * test sees (host_led_level) and can fail (host_led_rc), and during which
 * it can act (host_led_writing: what happens while a write is under way,
 * before the LED shows it); built with
 * HOST_NO_LED0, the board has no led0, and with HOST_SW0_PARENT_DISABLED
 * sw0's gpio-keys parent is disabled. Only mg_button.c and mg_led.c
 * include it. */

#ifndef HOST_SHIM_GPIO_H_
#define HOST_SHIM_GPIO_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DT_ALIAS(alias)                 alias
#define HOST_DT_CAT(a, b)               HOST_DT_CAT2(a, b)
#define HOST_DT_CAT2(a, b)              a##b
#define DT_NODE_EXISTS(id)              HOST_DT_CAT(HOST_DT_EXISTS_, id)
#define HOST_DT_EXISTS_sw0              1
#if defined(HOST_NO_LED0)
#define HOST_DT_EXISTS_led0             0
#else
#define HOST_DT_EXISTS_led0             1
#endif
#define DT_PARENT(id)                   id
#define DT_NODE_HAS_COMPAT(id, compat)  1
#define DT_NODE_HAS_STATUS(id, status)  HOST_DT_CAT(HOST_DT_OKAY_, id)
#if defined(HOST_SW0_PARENT_DISABLED)
#define HOST_DT_OKAY_sw0                0
#else
#define HOST_DT_OKAY_sw0                1
#endif
#define HOST_DT_OKAY_led0               1
#define GPIO_DT_SPEC_GET(id, prop)      {0}
#define GPIO_INPUT                      1
#define GPIO_OUTPUT_INACTIVE            2

struct gpio_dt_spec {
	uint8_t pin;
};

struct device;
struct gpio_callback;
typedef uint32_t gpio_port_pins_t;
typedef void (*gpio_callback_handler_t)(const struct device *port, struct gpio_callback *cb,
					gpio_port_pins_t pins);
struct gpio_callback {
	gpio_callback_handler_t handler;
	gpio_port_pins_t pin_mask;
};

extern int host_sw0_level, host_sw0_rc;
/* The callback on sw0's edges (the only pin anything adds one to), which the
 * test runs when it changes the pin. */
extern struct gpio_callback *host_sw0_callback;

static inline void gpio_init_callback(struct gpio_callback *cb, gpio_callback_handler_t handler,
				      gpio_port_pins_t pin_mask)
{
	cb->handler = handler;
	cb->pin_mask = pin_mask;
}

static inline int gpio_add_callback_dt(const struct gpio_dt_spec *spec, struct gpio_callback *cb)
{
	(void)spec;
	host_sw0_callback = cb;
	return 0;
}
extern int host_led_level, host_led_rc;
extern void (*host_led_writing)(int value);

static inline bool gpio_is_ready_dt(const struct gpio_dt_spec *spec)
{
	(void)spec;
	return true;
}

static inline int gpio_pin_get_dt(const struct gpio_dt_spec *spec)
{
	(void)spec;
	return host_sw0_rc ? host_sw0_rc : host_sw0_level;
}

static inline int gpio_pin_set_dt(const struct gpio_dt_spec *spec, int value)
{
	(void)spec;
	if (host_led_writing) {
		host_led_writing(value);
	}
	if (host_led_rc == 0) {
		host_led_level = value;
	}
	return host_led_rc;
}

static inline int gpio_pin_configure_dt(const struct gpio_dt_spec *spec, int flags)
{
	(void)spec;
	(void)flags;
	return 0;
}

#endif
