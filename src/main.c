#include <stdlib.h>
#include <sys/errno.h>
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

/* Per-servo context */
struct servo_ctx {
  const struct pwm_dt_spec *spec;
  uint32_t min;
  uint32_t max;
  const char *name;
};

static const struct servo_ctx servos[] = {
    {&pwm_pan, DT_PROP(PAN_SERVO_NODE, min_pulse),
     DT_PROP(PAN_SERVO_NODE, max_pulse), "Pan"},
    {&pwm_tilt, DT_PROP(TILT_SERVO_NODE, min_pulse),
     DT_PROP(TILT_SERVO_NODE, max_pulse), "Tilt"},
};

#define NUM_SERVOS (sizeof(servos) / sizeof(servos[0]))
#define PAN_IDX 0
#define TILT_IDX 1

/* Helper to set a servo to a specific angle (0–180°) */
static int set_servo_angle(size_t idx, int angle_deg) {
  if (idx >= NUM_SERVOS) {
    return -EINVAL;
  }
  if (angle_deg < 0 || angle_deg > 180) {
    return -EINVAL;
  }

  const struct servo_ctx *srv = &servos[idx];

  uint64_t pulse =
      srv->min + ((uint64_t)(srv->max - srv->min) * angle_deg) / 180U;

  return pwm_set_dt(srv->spec, srv->spec->period, pulse);
}

/* Command: servo pan <angle> */
static int cmd_servo_pan(const struct shell *sh, size_t argc, char **argv) {
  int err;
  long angle = shell_strtol(argv[1], 10, &err);
  if (err < 0) {
    LOG_ERR("Failed to parse %s. Error value: %d", argv[1], err);
    return -EINVAL;
  }

  if (angle < 0 || angle > 180) {
    shell_error(sh, "Invalid angle (must be 0-180)");
    return -EINVAL;
  }

  int ret = set_servo_angle(PAN_IDX, (int)angle);
  if (ret) {
    shell_error(sh, "Failed to set pan servo: %d", ret);
  } else {
    shell_print(sh, "Pan servo → %ld°", angle);
  }
  return ret;
}

/* Command: servo tilt <angle> */
static int cmd_servo_tilt(const struct shell *sh, size_t argc, char **argv) {
  int err;
  long angle = shell_strtol(argv[1], 10, &err);
  if (err < 0) {
    LOG_ERR("Failed to parse (%s). Error code: %d", argv[1], err);
    return -EINVAL;
  }
  if (angle < 0 || angle > 180) {
    shell_error(sh, "Invalid angle (must be 0-180)");
    return -EINVAL;
  }

  int ret = set_servo_angle(TILT_IDX, (int)angle);
  if (ret) {
    shell_error(sh, "Failed to set tilt servo: %d", ret);
  } else {
    shell_print(sh, "Tilt servo → %ld°", angle);
  }
  return ret;
}

/* Command: servo both <pan_angle> <tilt_angle> */
static int cmd_servo_both(const struct shell *sh, size_t argc, char **argv) {
  shell_print(sh, "Raw inputs: pan='%s', tilt='%s'", argv[1], argv[2]);

  int err;
  long pan_parsed = shell_strtol(argv[1], 10, &err);
  if (err < 0) {
    LOG_ERR("Failed to parse (%s). Error code: %d", argv[1], err);
    return -EINVAL;
  }
  long tilt_parsed = shell_strtol(argv[2], 10, &err);
  if (err < 0) {
    LOG_ERR("Failed to parse (%s). Error code: %d", argv[2], err);
    return -EINVAL;
  }

  shell_print(sh, "Parsed: pan=%ld, tilt=%ld", pan_parsed, tilt_parsed);

  if (pan_parsed > 180 || pan_parsed < 0 || tilt_parsed > 180 ||
      tilt_parsed < 0) {
    shell_error(sh, "Invalid angles: must be integers 0-180");
    return -EINVAL;
  }

  int ret_pan = set_servo_angle(PAN_IDX, (int)pan_parsed);
  int ret_tilt = set_servo_angle(TILT_IDX, (int)tilt_parsed);

  if (ret_pan || ret_tilt) {
    shell_error(sh, "Failed to set one or both servos");
  } else {
    shell_print(sh, "Pan → %ld°, Tilt → %ld°", pan_parsed, tilt_parsed);
  }
  return ret_pan ? ret_pan : ret_tilt;
}
/* Command: servo center */
static int cmd_servo_center(const struct shell *sh, size_t argc, char **argv) {
  int ret = 0;
  for (size_t i = 0; i < NUM_SERVOS; i++) {
    int r = set_servo_angle(i, 90);
    if (r)
      ret = r;
  }

  if (ret) {
    shell_error(sh, "Failed to center one or more servos");
  } else {
    shell_print(sh, "All servos centered (90°)");
  }
  return ret;
}

/* Register subcommands under "servo" */
SHELL_STATIC_SUBCMD_SET_CREATE(
    sub_servo_cmds,
    SHELL_CMD_ARG(pan, NULL, "Set pan angle: servo pan <0-180>", cmd_servo_pan,
                  2, 0),
    SHELL_CMD_ARG(tilt, NULL, "Set tilt angle: servo tilt <0-180>",
                  cmd_servo_tilt, 2, 0),
    SHELL_CMD_ARG(both, NULL, "Set both: servo both <pan 0-180> <tilt 0-180>",
                  cmd_servo_both, 3, 0),
    SHELL_CMD_ARG(center, NULL, "Center all servos", cmd_servo_center, 1, 0),
    SHELL_SUBCMD_SET_END);

SHELL_CMD_REGISTER(servo, &sub_servo_cmds, "Pan/tilt servo control", NULL);

static int servo_init(void) {
  for (size_t i = 0; i < NUM_SERVOS; i++) {
    if (!device_is_ready(servos[i].spec->dev)) {
      LOG_ERR("%s servo PWM device not ready", servos[i].name);
      return -ENODEV;
    }
  }

  /* Center all on boot */
  int ret = 0;
  for (size_t i = 0; i < NUM_SERVOS; i++) {
    int r = set_servo_angle(i, 90);
    if (r) {
      LOG_ERR("Failed to center %s servo on init", servos[i].name);
      ret = r;
    }
  }

  if (ret == 0) {
    LOG_INF("All %d servos initialized and centered (90°)", NUM_SERVOS);
  }
  return ret;
}

int main(void) {
  LOG_INF("USB CDC ACM Shell with Pan/Tilt Servo Control starting...");

  if (servo_init() < 0) {
    LOG_ERR("Servo initialization failed");
  } else {
    LOG_INF("Servos ready – use 'servo' commands in shell");
  }

  while (1) {
    k_sleep(K_FOREVER);
  }

  return 0;
}
