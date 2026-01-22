#include "zephyr/devicetree.h"
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/shell/shell.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define PAN_SERVO_NODE DT_ALIAS(servo_pan)
#define TILT_SERVO_NODE DT_ALIAS(servo_tilt)
#define PWM_PERIOD PWM_MSEC(20)

static const struct pwm_dt_spec pwm_pan = PWM_DT_SPEC_GET(PAN_SERVO_NODE);
static const struct pwm_dt_spec pwm_tilt = PWM_DT_SPEC_GET(TILT_SERVO_NODE);

int servo_init(void) {
  if (!pwm_is_ready_dt(&pwm_pan) || !pwm_is_ready_dt(&pwm_tilt)) {
    return -ENODEV;
  }

  int ret =
      pwm_set_dt(&pwm_pan, PWM_PERIOD, DT_PROP(PAN_SERVO_NODE, min_pulse));
  if (ret) {
    LOG_ERR("pwm_set_dt returned %d for pan servo", ret);
    return ret;
  }

  ret = pwm_set_dt(&pwm_tilt, PWM_PERIOD, DT_PROP(TILT_SERVO_NODE, min_pulse));
  if (ret) {
    LOG_ERR("pwm_set_dt returned %d for tilt servo", ret);
    return ret;
  }

  return 0;
}

int main(void) {
  LOG_INF("USB CDC ACM Shell with Servo Control starting...");

  /* Give USB time to enumerate */
  k_sleep(K_SECONDS(2));
  if (servo_init() < 0) {
    LOG_ERR("servo initialization failed");
  }
  /* Shell runs in background */
  while (1) {
    k_sleep(K_FOREVER);
  }

  return 0;
}
