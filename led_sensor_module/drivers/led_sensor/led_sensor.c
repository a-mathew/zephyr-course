#define DT_DRV_COMPAT custom_led_sensor

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <custom_drivers/led_sensor.h> //l6-task2
LOG_MODULE_REGISTER(led_sensor, CONFIG_SENSOR_LOG_LEVEL);

struct led_sensor_config {
	struct gpio_dt_spec led;
};

struct led_sensor_data {
	bool inverted;
};

static int led_sensor_sample_fetch(const struct device *dev,
				   enum sensor_channel chan)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;

	ARG_UNUSED(chan);

	return gpio_pin_set_dt(&cfg->led, data->inverted ? 0 : 1);
}

static int led_sensor_channel_get(const struct device *dev,
				  enum sensor_channel chan,
				  struct sensor_value *val)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;
	int state;

	ARG_UNUSED(chan);

	state = gpio_pin_get_dt(&cfg->led);
	if (state < 0) {
		return state;
	}

	val->val1 = state;
	val->val2 = 0;

	return gpio_pin_set_dt(&cfg->led, data->inverted ? 1 : 0);
}

static DEVICE_API(sensor, led_sensor_api) = {
	.sample_fetch = led_sensor_sample_fetch,
	.channel_get = led_sensor_channel_get,
};

static int led_sensor_init(const struct device *dev)
{
	const struct led_sensor_config *cfg = dev->config;

	if (!gpio_is_ready_dt(&cfg->led)) {
		return -ENODEV;
	}

	return gpio_pin_configure_dt(&cfg->led, GPIO_OUTPUT_INACTIVE);
}

int led_sensor_set_inverted(const struct device *dev, bool inverted)
{
	struct led_sensor_data *data = dev->data;

	data->inverted = inverted;
	LOG_INF("inverted = %d", inverted);
	return 0;
}

#define LED_SENSOR_DEFINE(inst)						\
	static struct led_sensor_data data_##inst;			\
	static const struct led_sensor_config cfg_##inst = {		\
		.led = GPIO_DT_SPEC_INST_GET(inst, led_gpios),		\
	};								\
	DEVICE_DT_INST_DEFINE(inst,					\
		led_sensor_init, NULL,					\
		&data_##inst, &cfg_##inst,				\
		POST_KERNEL, CONFIG_SENSOR_INIT_PRIORITY,		\
		&led_sensor_api)

DT_INST_FOREACH_STATUS_OKAY(LED_SENSOR_DEFINE)

int led_sensor_get_status(const struct device *dev, bool *inverted, bool *led_on)
{
	const struct led_sensor_config *cfg = dev->config;
	struct led_sensor_data *data = dev->data;
	int state;

	state = gpio_pin_get_dt(&cfg->led);
	if (state < 0) {
		return state;
	}

	*inverted = data->inverted;
	*led_on = (state == 1);
	return 0;
}
