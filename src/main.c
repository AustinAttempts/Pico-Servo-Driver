#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/dt-bindings/pwm/pwm.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/shell/shell.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define PAN_SERVO_NODE DT_ALIAS(servo_pan)
#define TILT_SERVO_NODE DT_ALIAS(servo_tilt)

static const struct pwm_dt_spec pwm_pan = PWM_DT_SPEC_GET(PAN_SERVO_NODE);
static const struct pwm_dt_spec pwm_tilt = PWM_DT_SPEC_GET(TILT_SERVO_NODE);

static int servo_init(void) {
  if (!device_is_ready(pwm_pan.dev)) {
    LOG_ERR("Pan servo PWM device not ready");
    return -ENODEV;
  }
  if (!device_is_ready(pwm_tilt.dev)) {
    LOG_ERR("Tilt servo PWM device not ready");
    return -ENODEV;
  }

  /* Compute middle position (90°) for pan servo */
  uint32_t pan_min_us = DT_PROP(PAN_SERVO_NODE, min_pulse);
  uint32_t pan_max_us = DT_PROP(PAN_SERVO_NODE, max_pulse);
  uint32_t pan_mid_us = (pan_min_us + pan_max_us) / 2;
  uint32_t pan_mid_ns = PWM_USEC(pan_mid_us);

  int ret = pwm_set_dt(&pwm_pan, pwm_pan.period, pan_mid_ns);
  if (ret) {
    LOG_ERR("Failed to set pan servo to middle: %d", ret);
    return ret;
  }

  /* Compute middle position (90°) for tilt servo */
  uint32_t tilt_min_us = DT_PROP(TILT_SERVO_NODE, min_pulse);
  uint32_t tilt_max_us = DT_PROP(TILT_SERVO_NODE, max_pulse);
  uint32_t tilt_mid_us = (tilt_min_us + tilt_max_us) / 2;
  uint32_t tilt_mid_ns = PWM_USEC(tilt_mid_us);

  ret = pwm_set_dt(&pwm_tilt, pwm_tilt.period, tilt_mid_ns);
  if (ret) {
    LOG_ERR("Failed to set tilt servo to middle: %d", ret);
    return ret;
  }

  LOG_INF("Servos initialized and moved to middle position (90°)");
  return 0;
}

int main(void) {
  LOG_INF("USB CDC ACM Shell with Servo Control starting...");

  if (servo_init() < 0) {
    LOG_ERR("Servo initialization failed");
    /* Continue anyway so shell still works */
  } else {
    LOG_INF("Servos ready at 90°");
  }

  /* Keep the application alive for the background shell */
  while (1) {
    k_sleep(K_FOREVER);
  }

  return 0;
}
