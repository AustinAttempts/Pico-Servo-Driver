/*
 * Copyright (c) 2019 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "zephyr/logging/log_core.h"
#include <zephyr/app_version.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main(void) {
  LOG_INF("USB CDC ACM Shell started");
  LOG_INF("Connect via serial terminal to see this shell");

  while (1) {
    k_sleep(K_SECONDS(5));
    LOG_INF("Heartbeat - shell is running");
  }

  return 0;
}
