#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <SoftwareSerial.h>

// WiFi 配置
const char* ssid = "test";
const char* password = "264250liu";

// MQTT 服务器配置
const char* mqtt_server = "192.168.170.153";
const int mqtt_port = 1883;
const char* mqtt_username = "mqtt1";
const char* mqtt_password = "123456";
const char* client_id = "esp8266";

// 串口配置（与 STM32 通信）
#define BAUD_RATE 115200

// 板载灯配置（NodeMCU 1.0 的板载灯连接在 GPIO2 上）
#define LED_PIN 2

// 软件串口配置（与 STM32 通信）
#define STM32_RX D2 // GPIO4，接收 STM32 发送的数据
#define STM32_TX D1 // GPIO5，发送数据到 STM32
SoftwareSerial stm32Serial(STM32_RX, STM32_TX); // RX, TX

WiFiClient espClient;
PubSubClient client(espClient);

// 函数声明
void reconnect();

void setup() {
  // 初始化硬件串口（与电脑通信）
  Serial.begin(BAUD_RATE);
  
  // 初始化软件串口（与 STM32 通信）
  stm32Serial.begin(BAUD_RATE);
  
  // 初始化板载灯引脚
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW); // 初始状态为熄灭
  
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
  
  // WiFi 连接成功后，板载灯亮起
  digitalWrite(LED_PIN, HIGH);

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
  // 控制灯的状态（WiFi 连接时灯亮）
  digitalWrite(LED_PIN, WiFi.status() == WL_CONNECTED ? HIGH : LOW);
  
  // 检查 MQTT 连接
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // 读取 STM32 发送的数据
  if (stm32Serial.available()) {
    String data = stm32Serial.readStringUntil('\n');
    if (data.length() > 0) {
      Serial.print("Received from STM32: ");
      Serial.println(data);
      
      // 发布到 MQTT 服务器
      client.publish("testdata", data.c_str());
      Serial.println("Published to MQTT");
      Serial.println("Topic: testdata");
    }
  }
  
  // 发送 "11" 到 MQTT 服务器
  static unsigned long lastSendTime = 0;
  if (millis() - lastSendTime > 5000) { // 每 5 秒发送一次
    lastSendTime = millis();
    client.publish("testdata", "11");
    Serial.println("Sent '11' to MQTT");
  }
}

void reconnect() {
  unsigned long mqttStartTime = millis();
  while (!client.connected() && millis() - mqttStartTime < 30000) { // 30秒超时
    Serial.print("Attempting MQTT connection to ");
    Serial.print(mqtt_server);
    Serial.print(":");
    Serial.println(mqtt_port);
    
    if (client.connect(client_id, mqtt_username, mqtt_password)) {
      Serial.println("MQTT connected successfully!");
    } else {
      Serial.print("MQTT connection failed, rc=");
      Serial.print(client.state());
      Serial.print(", attempting to connect to ");
      Serial.print(mqtt_server);
      Serial.print(":");
      Serial.println(mqtt_port);
      Serial.println("Retrying in 2 seconds...");
      delay(2000);
    }
  }
  
  if (!client.connected()) {
    Serial.println("MQTT connection timeout after 30 seconds");
    Serial.print("Failed to connect to MQTT server at ");
    Serial.print(mqtt_server);
    Serial.print(":");
    Serial.println(mqtt_port);
  }
}