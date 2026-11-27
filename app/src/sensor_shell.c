#include <stdlib.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/shell/shell.h>

#include <custom_drivers/led_sensor.h>

static const struct device *const led_dev = DEVICE_DT_GET_ANY(custom_led_sensor);

static int cmd_sensor_fetch(const struct shell *sh, size_t argc, char **argv)
{
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!device_is_ready(led_dev)) {
		shell_error(sh, "Device not ready");
		return -ENODEV;
	}

	ret = sensor_sample_fetch(led_dev);
	if (ret < 0) {
		shell_error(sh, "sensor_sample_fetch failed: %d", ret);
		return ret;
	}

	shell_print(sh, "Fetch done");
	return 0;
}

static int cmd_sensor_read(const struct shell *sh, size_t argc, char **argv)
{
	struct sensor_value val;
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!device_is_ready(led_dev)) {
		shell_error(sh, "Device not ready");
		return -ENODEV;
	}

	ret = sensor_channel_get(led_dev, SENSOR_CHAN_ALL, &val);
	if (ret < 0) {
		shell_error(sh, "sensor_channel_get failed: %d", ret);
		return ret;
	}

	shell_print(sh, "Value: %d", val.val1);
	return 0;
}

static int cmd_sensor_info(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (led_dev == NULL) {
		shell_error(sh, "No LED sensor in the devicetree");
		return -ENODEV;
	}

	shell_print(sh, "Name:  %s", led_dev->name);
	shell_print(sh, "Ready: %s", device_is_ready(led_dev) ? "yes" : "no");
	return 0;
}

static int cmd_sensor_set(const struct shell *sh, size_t argc, char **argv)
{
	char *end;
	long value;
	int ret;

	if (argc < 2) {
		shell_error(sh, "Missing value. Usage: sensor set <0|1>");
		return -EINVAL;
	}

	value = strtol(argv[1], &end, 10);
	if (end == argv[1] || *end != '\0' || value < 0 || value > 1) {
		shell_error(sh, "Invalid value '%s'. Allowed: 0 or 1", argv[1]);
		return -EINVAL;
	}

	if (!device_is_ready(led_dev)) {
		shell_error(sh, "Device not ready");
		return -ENODEV;
	}

	ret = led_sensor_set_inverted(led_dev, value == 1);
	if (ret < 0) {
		shell_error(sh, "led_sensor_set_inverted failed: %d", ret);
		return ret;
	}

	shell_print(sh, "Inverted set to %ld", value);
	return 0;
}

static int cmd_sensor_status(const struct shell *sh, size_t argc, char **argv)
{
	bool inverted;
	bool led_on;
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	if (!device_is_ready(led_dev)) {
		shell_error(sh, "Device not ready");
		return -ENODEV;
	}

	ret = led_sensor_get_status(led_dev, &inverted, &led_on);
	if (ret < 0) {
		shell_error(sh, "led_sensor_get_status failed: %d", ret);
		return ret;
	}

	shell_print(sh, "Inverted: %d", inverted ? 1 : 0);
	shell_print(sh, "LED:      %s", led_on ? "on" : "off");
	return 0;
}
SHELL_STATIC_SUBCMD_SET_CREATE(sub_sensor,
	SHELL_CMD(fetch, NULL, "Call sensor_sample_fetch() (LED on)", cmd_sensor_fetch),
	SHELL_CMD(read, NULL, "Call sensor_channel_get() and print the result (LED off)",
		  cmd_sensor_read),
	SHELL_CMD(info, NULL, "Print device name and ready state", cmd_sensor_info),
	SHELL_CMD_ARG(set, NULL, "Set inverted mode: sensor set <0|1>", cmd_sensor_set, 1, 1),
        SHELL_CMD(status, NULL, "Print inverted setting and LED state", cmd_sensor_status),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(sensor, &sub_sensor, "LED sensor commands", NULL);
