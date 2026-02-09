/* MQTT Mutual Authentication Example */

#include <stdio.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sntp.h"
#include "protocol_examples_common.h"

#include "mqtt_manager.h"

static const char *TAG = "app_main";

static void mqtt_on_message(const char *topic, int topic_len, const char *data, int data_len)
{
	printf("TOPIC=%.*s\r\n", topic_len, topic);
	printf("DATA=%.*s\r\n", data_len, data);
}

static void sntp_sync_time_blocking(void)
{
	// Simple SNTP setup to ensure TLS has a valid system time.
	esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
	esp_sntp_setservername(0, "pool.ntp.org");
	esp_sntp_init();

	time_t now = 0;
	struct tm timeinfo = {0};
	int retry = 0;
	const int retry_count = 15;
	while (timeinfo.tm_year < (2016 - 1900) && retry < retry_count) {
		ESP_LOGI(TAG, "Waiting for system time sync... (%d/%d)", retry + 1, retry_count);
		vTaskDelay(pdMS_TO_TICKS(2000));
		time(&now);
		localtime_r(&now, &timeinfo);
		retry++;
	}

	if (timeinfo.tm_year < (2016 - 1900)) {
		ESP_LOGW(TAG, "Time sync failed; TLS may fail");
	} else {
		char time_str[32] = {0};
		strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &timeinfo);
		ESP_LOGI(TAG, "System time set: %s", time_str);
	}
}

void app_main(void)
{
	ESP_LOGI(TAG, "[APP] Startup");
	ESP_ERROR_CHECK(nvs_flash_init());
	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());

	// Bring up Wi-Fi or Ethernet.
	ESP_ERROR_CHECK(example_connect());

	// Sync system time before MQTT/TLS.
	sntp_sync_time_blocking();

	mqtt_manager_set_message_cb(mqtt_on_message);

	// Replace with your AWS IoT endpoint hostname.
	ESP_ERROR_CHECK(mqtt_manager_init("mqtts://a1mclmn18e5eq5-ats.iot.ap-south-1.amazonaws.com:8883"));

	// Example actions.
	ESP_ERROR_CHECK(mqtt_manager_action(MQTT_MANAGER_ACTION_SUBSCRIBE, "/topic/qos0", NULL));
	ESP_ERROR_CHECK(mqtt_manager_action(MQTT_MANAGER_ACTION_PUBLISH, "/topic/qos0", "{\"hello\":\"world\"}"));
}
