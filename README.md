# ESP-IDF AWS IoT Core MQTT Mutual TLS

Minimal ESP-IDF wrapper around ESP-MQTT for AWS IoT Core mutual TLS. The library hides the ESP-MQTT event plumbing and exposes a small API for `init`, `subscribe`, `unsubscribe`, and `publish`.

## Supported Targets

ESP32, ESP32-C2, ESP32-C3, ESP32-C5, ESP32-C6, ESP32-C61, ESP32-H2, ESP32-P4, ESP32-S2, ESP32-S3.

## What This Does

- Connects to Wi-Fi or Ethernet using the Example Connection component.
- Establishes an MQTT over TLS session with device cert + key.
- Syncs time using SNTP (required for TLS).
- Subscribes, publishes, and logs received messages.

## How It Works

- `app_main.c` brings up networking, syncs time via SNTP, then initializes the MQTT wrapper.
- `mqtt_manager.c` owns the ESP-MQTT client, handles events, and queues actions until connected.
- TLS materials are embedded from `main/certs/` and passed into ESP-MQTT config.

## Project Layout

```
main/
	app_main.c          # app entry point (network + SNTP + wrapper usage)
	mqtt_manager.c      # wrapper implementation
	mqtt_manager.h      # wrapper API
	certs/              # aws_root_ca.pem, client.crt, client.key
```

## Requirements

- ESP-IDF installed and configured.
- An ESP32-class board with network connectivity.
- AWS IoT Core set up in your AWS account.
- OpenSSL available on your machine.

## Setup

### 1) Configure network credentials

Open menuconfig and set Wi-Fi or Ethernet settings:

```
idf.py menuconfig
```

Navigate to Example Connection Configuration and set your credentials.

### 2) Create AWS IoT Core credentials

In AWS IoT Core:

1) Create a Thing.
2) Create and attach a policy that allows connect, publish, subscribe, and receive for your MQTT topics.
3) Create and activate a device certificate and download the certificate and private key.
4) Download Amazon Root CA 1.

Place the credentials in [main/certs/](main/certs/) with these exact names:

```
main/certs/aws_root_ca.pem
main/certs/client.crt
main/certs/client.key
```

Note: the placeholder `client.crt` and `client.key` in this repo will compile, but they will not authenticate successfully.

### 3) Set your AWS IoT endpoint

Update the broker URI in [main/app_main.c](main/app_main.c) to your AWS IoT Core endpoint:

```
mqtts://YOUR_ENDPOINT-ats.iot.YOUR_REGION.amazonaws.com:8883
```

### 4) Build, flash, and monitor

```
idf.py -p PORT build flash monitor
```

To exit the monitor: Ctrl+].

## Wrapper API

Header: [main/mqtt_manager.h](main/mqtt_manager.h)

```c
esp_err_t mqtt_manager_init(const char *endpoint);
void mqtt_manager_set_message_cb(mqtt_manager_message_cb_t cb);
esp_err_t mqtt_manager_action(mqtt_manager_action_t action,
							  const char *topic,
							  const char *message);
```

Minimal usage:

```c
static void on_msg(const char *topic, int topic_len, const char *data, int data_len) {
	printf("TOPIC=%.*s\r\n", topic_len, topic);
	printf("DATA=%.*s\r\n", data_len, data);
}

mqtt_manager_set_message_cb(on_msg);
mqtt_manager_init("mqtts://YOUR_ENDPOINT-ats.iot.YOUR_REGION.amazonaws.com:8883");
mqtt_manager_action(MQTT_MANAGER_ACTION_SUBSCRIBE, "/topic/qos0", NULL);
mqtt_manager_action(MQTT_MANAGER_ACTION_PUBLISH, "/topic/qos0", "{\"hello\":\"world\"}");
```

Example usage is in [main/app_main.c](main/app_main.c).

## Expected Output

Example logs after a successful connection:

```
I (3964) MQTT_CLIENT: Sending MQTT CONNECT message, type: 1, id: 0000
I (4164) MQTTS_EXAMPLE: AWS_MQTT_EVENT_CONNECTED
I (4174) MQTTS_EXAMPLE: sent publish successful, msg_id=41464
I (4484) MQTTS_EXAMPLE: AWS_MQTT_EVENT_SUBSCRIBED, msg_id=17886
I (4884) MQTTS_EXAMPLE: AWS_MQTT_EVENT_DATA
TOPIC=/topic/qos0
DATA=data
```
## Troubleshooting

- TLS handshake errors (`esp-tls: 0x8008`, `EOF`) usually mean time is wrong, endpoint is wrong, or certs do not match.
- Ensure SNTP succeeds and system time is after 2016 before calling MQTT.
- Confirm the endpoint exactly matches your AWS IoT Core console.
- Verify `client.crt` matches `client.key` and the cert is attached to your Thing.
- Use Amazon Root CA 1 for ATS endpoints.

## AWS IoT Policy Example

Attach a policy like this to your certificate (tighten the topic ARNs as needed):

```json
{
	"Version": "2012-10-17",
	"Statement": [
		{
			"Effect": "Allow",
			"Action": ["iot:Connect"],
			"Resource": ["*"]
		},
		{
			"Effect": "Allow",
			"Action": ["iot:Publish", "iot:Receive"],
			"Resource": ["*"]
		},
		{
			"Effect": "Allow",
			"Action": ["iot:Subscribe"],
			"Resource": ["*"]
		}
	]
}
```

## Notes

- If TLS handshake fails, verify that all certs are PEM and that the endpoint matches your AWS region.
- The embedded cert files are configured in [main/CMakeLists.txt](main/CMakeLists.txt).
- The included .gitignore excludes build artifacts and private certs/keys; only the public AWS root CA is tracked.

