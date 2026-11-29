#ifndef CONFIG_H
#define CONFIG_H

#define WIFI_SSID "SUA_REDE_WIFI"
#define WIFI_SENHA "SUA_SENHA_WIFI"

#define MQTT_HOST "broker.exemplo.com"
#define MQTT_PORT 1883
#define MQTT_USUARIO ""
#define MQTT_SENHA ""
#define MQTT_CLIENT_ID "esteira-esp32"

#define MQTT_TOPICO_TELEMETRIA "esteira/telemetria"
#define MQTT_TOPICO_AJUSTE "esteira/ajuste"

#define UART_RX_PIN 16
#define UART_TX_PIN 17
#define UART_BAUD 115200

#endif
