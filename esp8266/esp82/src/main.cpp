#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// WiFi 配置
const char* ssid = "星爷劝你别玩了";
const char* password = "264250liu";

// MQTT 服务器配置
const char* mqtt_server = "192.168.149.133";
const int mqtt_port = 1883;
const char* mqtt_username = "mqtt1";
const char* mqtt_password = "123456";
const char* client_id = "esp8266";

// 串口配置（与 STM32 通信）
#define BAUD_RATE 115200

WiFiClient espClient;
PubSubClient client(espClient);

// 函数声明
void reconnect();

void setup() {
  // 初始化串口（与 STM32 通信）
  Serial.begin(BAUD_RATE);
  
  // 连接 WiFi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // 连接 MQTT 服务器
  client.setServer(mqtt_server, mqtt_port);
  while (!client.connected()) {
    Serial.println("Connecting to MQTT server...");
    if (client.connect(client_id, mqtt_username, mqtt_password)) {
      Serial.println("MQTT connected");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" Retrying in 2 seconds...");
      delay(2000);
    }
  }
}

void loop() {
  // 检查 MQTT 连接
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // 读取 STM32 发送的数据
  if (Serial.available()) {
    String data = Serial.readStringUntil('\n');
    if (data.length() > 0) {
      Serial.print("Received from STM32: ");
      Serial.println(data);
      
      // 发布到 MQTT 服务器
      client.publish("dt2914/testTopic", data.c_str());
      Serial.println("Published to MQTT");
      Serial.println("Topic: dt2914/testTopic");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.println("Attempting MQTT connection...");
    if (client.connect(client_id, mqtt_username, mqtt_password)) {
      Serial.println("MQTT connected");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" Retrying in 5 seconds...");
      delay(5000);
    }
  }
}