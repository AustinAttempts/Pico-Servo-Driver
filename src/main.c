/*
 * Copyright (c) 2019 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "zephyr/devicetree.h"
#include "zephyr/logging/log_core.h"
#include <stdint.h>
#include <zephyr/app_version.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/* Servo structure to hold PWM sec and configuration */
struct servo {
  struct pwm_dt_spec pwm;
  uint32_t min_pulse_us;
  uint32_t max_pulse_us;
  const char *label;
};

/* initalize a servo from devicetree */
#define SERVO_INIT(node_id)                                                    \
  {.pwm = PWM_DT_SPEC_GET(node_id),                                            \
   .min_pulse_us = DT_PROP_OR(node_id, min_pulse, 1000),                       \
   .max_pulse_us = DT_PROP_OR(node_id, max_pulse, 2000),                       \
   .label = DT_PROP_OR(node_id, label, "")}

/* Define all servos from devicetree */
static struct servo servos[] = {
    SERVO_INIT(DT_NODELABEL(servo_0)),
    SERVO_INIT(DT_NODELABEL(servo_1)),
};
#define NUM_SERVOS ARRAY_SIZE(servos)

int servos_init(void) {
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (!device_is_ready(servos[i].pwm.dev)) {
      LOG_ERR("Failed tp initalize servo %d: %s", i, servos[i].label);
      return -ENODEV;
    }
  }

  return 0;
}

int main(void) {
  LOG_INF("USB CDC ACM Shell started");
  LOG_INF("Connect via serial terminal to see this shell");

  int ret;
  ret = servos_init();
  if (ret < 0) {
    LOG_ERR("Failed to initalize servos: %d", ret);
    return 0;
  }

  LOG_INF("Servos initalized");

  while (1) {
    k_sleep(K_FOREVER);
  }

  return 0;
}
