#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_log.h>
#include <esp_now.h>
#include <esp_timer.h>
#include <mqtt_client.h>

#include "../common/battery_display.h"
#include "../common/bridge_frames.h"
#include "../common/runtime.h"
#include "../common/artnet.h"
#include "control_page.h"
#include "mqtt_command.h"
#include "../common/espnow_command.h"
#include "../common/timing_log.h"

#include <atomic>
#include <cinttypes>
#include <cstdarg>
#include <cstdio>

namespace {
constexpr dmx_port_t dmxPort = DMX_NUM_0;
constexpr int txPin = 43;
constexpr int rxPin = 44;
constexpr int enablePin = 10;
constexpr uint8_t triggerPin = 6;
constexpr int64_t espNowTriggerWindowUs = 500000;
static_assert(DMX_PACKET_SIZE == artnet::maxSlots + 1, "Art-Net must fit the DMX frame");
static_assert(DMX_PACKET_SIZE == espnow::maxChannel + 1, "ESP-NOW channels must fit the DMX frame");
static_assert(DMX_PACKET_SIZE == bridge_frames::slots + 1, "Bridge channels must fit the DMX frame");

enum class InputMode { http, artnet, mqtt, espnow };

WebServer server(80);
WiFiUDP artnetUdp;
InputMode inputMode = InputMode::http;
IPAddress artnetSender;
uint8_t lastArtNetSequence = 0;
unsigned long lastArtNetTime = 0;
int64_t lastArtNetReceivedUs = -1;
int64_t shownArtNetAgeSeconds = -1;
auto &display = M5.Display;
bool displayReady = false;
uint8_t channels[DMX_PACKET_SIZE] = {};
portMUX_TYPE channelsLock = portMUX_INITIALIZER_UNLOCKED;
std::atomic<bool> dmxReady{false};
TimingLog timingLog;
int64_t pendingTriggerUs = -1;
int64_t pendingDmxTriggerUs = -1;
esp_mqtt_client_handle_t mqttClient = nullptr;
std::atomic<bool> mqttConnected{false};
constexpr char mqttTopic[] = mqtt_topic "/dmx/set";
bool mqttAccepting = false;
bool espNowStarted = false;
bool espNowAccepting = false;
mqtt::Command pendingCommandDisplay{};
bridge_frames::Assembly espNowBridgeFrame;
bool pendingFullFrameDisplay = false;
bool fullFrameShown = false;

int logToUsb(const char *format, va_list args) {
  char text[256];
  const int length = vsnprintf(text, sizeof(text), format, args);
  if (length <= 0) {
    return length;
  }
  const size_t count = min(static_cast<size_t>(length), sizeof(text) - 1);
  return Serial.write(reinterpret_cast<const uint8_t *>(text), count);
}

void showWifiStatus(const char *status, const IPAddress *ip = nullptr) {
  if (!displayReady) {
    return;
  }
  display.startWrite();
  display.fillRect(0, 0, display.width() - dmx_node::batteryWidth, dmx_node::batteryRowHeight, TFT_BLACK);
  display.fillRect(0, dmx_node::batteryRowHeight, display.width(), 52 - dmx_node::batteryRowHeight, TFT_BLACK);
  display.setCursor(8, 8);
  display.print(status);
  if (ip) {
    display.setCursor(8, 32);
    display.print(*ip);
  }
  display.endWrite();
}

void showInputMode() {
  fullFrameShown = false;
  if (!displayReady) {
    return;
  }
  display.startWrite();
  display.fillRect(0, 52, display.width(), 22, TFT_BLACK);
  display.setCursor(8, 54);
  switch (inputMode) {
    case InputMode::http: display.print("Input: HTTP"); break;
    case InputMode::artnet: display.print("Input: Art-Net"); break;
    case InputMode::mqtt: display.print("Input: MQTT"); break;
    case InputMode::espnow: display.print("Input: ESP-NOW"); break;
  }
  display.fillRect(0, 76, display.width(), 24, TFT_BLACK);
  display.setCursor(8, 78);
  display.print(inputMode == InputMode::artnet ? "Last Art-Net packet" : "Last DMX command");
  display.fillRect(0, 102, display.width(), display.height() - 102, TFT_BLACK);
  display.setCursor(8, 106);
  display.print("None yet");
  display.endWrite();
}

void showArtNetAge() {
  if (!displayReady || lastArtNetReceivedUs < 0) return;
  const int64_t seconds = (esp_timer_get_time() - lastArtNetReceivedUs) / 1000000;
  if (seconds == shownArtNetAgeSeconds) return;
  shownArtNetAgeSeconds = seconds;

  display.startWrite();
  display.fillRect(0, 102, display.width(), display.height() - 102, TFT_BLACK);
  display.setCursor(8, 106);
  if (seconds == 0) {
    display.print("Just received");
  } else {
    display.printf("%" PRId64 " s ago", seconds);
  }
  display.endWrite();
}

void showLastCommand(int channel, int value) {
  fullFrameShown = false;
  if (!displayReady) {
    return;
  }
  display.startWrite();
  display.fillRect(0, 102, display.width(), display.height() - 102, TFT_BLACK);
  display.setCursor(8, 106);
  display.printf("CH %d = %d", channel, value);
  display.endWrite();
}

void showFullFrame() {
  if (!displayReady || fullFrameShown) return;
  fullFrameShown = true;
  display.fillRect(0, 102, display.width(), display.height() - 102, TFT_BLACK);
  display.setCursor(8, 106);
  display.print("512 channels");
}

void applyFullFrameLocked(const uint8_t *values) {
  memcpy(channels + 1, values, bridge_frames::slots);
  pendingDmxTriggerUs = -1;
  pendingTriggerUs = -1;
  pendingCommandDisplay = {};
  pendingFullFrameDisplay = true;
}

void IRAM_ATTR captureTrigger() {
  const int64_t nowUs = esp_timer_get_time();
  portENTER_CRITICAL_ISR(&channelsLock);
  pendingTriggerUs = nowUs;
  portEXIT_CRITICAL_ISR(&channelsLock);
}

void transmitDmx(void *) {
  uint8_t frame[DMX_PACKET_SIZE];
  TickType_t lastFrame = xTaskGetTickCount();
  for (;;) {
    portENTER_CRITICAL(&channelsLock);
    memcpy(frame, channels, sizeof(frame));
    const int64_t triggerUs = pendingDmxTriggerUs;
    pendingDmxTriggerUs = -1;
    portEXIT_CRITICAL(&channelsLock);

    int64_t dispatchUs = -1;
    bool sent = false;
    if (dmx_write(dmxPort, frame, sizeof(frame)) == sizeof(frame)) {
      if (triggerUs >= 0) dispatchUs = esp_timer_get_time();
      sent = dmx_send_num(dmxPort, sizeof(frame)) == sizeof(frame) &&
             dmx_wait_sent(dmxPort, DMX_TIMEOUT_TICK);
    }
    dmxReady.store(sent);
    if (triggerUs >= 0) {
      char line[96];
      snprintf(line, sizeof(line), "receiver_espnow,dmx_frame,%" PRId64 ",%" PRId64 ",%s",
               triggerUs, dispatchUs, sent ? "ok" : "failed");
      timingLog.append(line);
    }
    if (!sent) {
      Serial.println("DMX frame transmission failed; retrying.");
      vTaskDelay(pdMS_TO_TICKS(1000));
      lastFrame = xTaskGetTickCount();
    }
    vTaskDelayUntil(&lastFrame, pdMS_TO_TICKS(30));
  }
}

int parseNumber(const String &text, int max) {
  if (text.isEmpty() || text.length() > 3) {
    return -1;
  }
  int value = 0;
  for (unsigned int i = 0; i < text.length(); ++i) {
    const char digit = text[i];
    if (digit < '0' || digit > '9') {
      return -1;
    }
    value = value * 10 + (digit - '0');
  }
  return value <= max ? value : -1;
}

void recordReceiverTiming(const char *line) {
  timingLog.append(line);
  Serial.println(line);
}

void setChannel() {
  if (inputMode != InputMode::http) {
    server.send(409, "text/plain", "Switch to HTTP mode to set a channel\n");
    return;
  }
  const int channel = parseNumber(server.arg("channel"), DMX_PACKET_SIZE - 1);
  const int value = parseNumber(server.arg("value"), 255);
  if (server.args() != 2 || channel < 1 || value < 0) {
    server.send(400, "text/plain", "Expected channel=1..512 and value=0..255\n");
    return;
  }
  if (!dmxReady.load()) {
    server.send(503, "text/plain", "DMX transmitter is not ready\n");
    return;
  }

  static unsigned long requestId = 0;
  const unsigned long id = ++requestId;
  portENTER_CRITICAL(&channelsLock);
  pendingDmxTriggerUs = -1;
  channels[channel] = static_cast<uint8_t>(value);
  portEXIT_CRITICAL(&channelsLock);
  char logLine[96];
  snprintf(logLine, sizeof(logLine), "receiver_http,%lu,dmx_applied,%" PRId64 ",%d,%d",
           id, esp_timer_get_time(), channel, value);
  recordReceiverTiming(logLine);
  server.send(204);
  snprintf(logLine, sizeof(logLine), "receiver_http,%lu,response_returned,%" PRId64 ",204", id, esp_timer_get_time());
  recordReceiverTiming(logLine);
  showLastCommand(channel, value);
}

void setFullFrame() {
  if (inputMode != InputMode::http) {
    server.send(409, "text/plain", "Switch to HTTP mode to set a frame\n");
    return;
  }
  const String body = server.arg("plain");
  uint8_t values[bridge_frames::slots];
  if (!bridge_frames::decodeHex(body.c_str(), body.length(), values)) {
    server.send(400, "text/plain", "Expected 512 channels as lowercase hex\n");
    return;
  }
  if (!dmxReady.load()) {
    server.send(503, "text/plain", "DMX transmitter is not ready\n");
    return;
  }
  portENTER_CRITICAL(&channelsLock);
  applyFullFrameLocked(values);
  portEXIT_CRITICAL(&channelsLock);
  server.send(204);
  showFullFrame();
}

int64_t applyAsyncCommand(const bool &accepting, int channel, int value, int64_t receivedUs = -1) {
  // Network callbacks update the DMX buffer; only the Arduino loop draws the display.
  int64_t triggerUs = -1;
  portENTER_CRITICAL(&channelsLock);
  if (accepting) {
    if (receivedUs >= 0 && pendingTriggerUs >= 0 && pendingTriggerUs <= receivedUs) {
      if (receivedUs - pendingTriggerUs <= espNowTriggerWindowUs) triggerUs = pendingTriggerUs;
      pendingTriggerUs = -1;
    }
    channels[channel] = static_cast<uint8_t>(value);
    pendingCommandDisplay = {channel, value};
    pendingFullFrameDisplay = false;
    pendingDmxTriggerUs = triggerUs;
  }
  portEXIT_CRITICAL(&channelsLock);
  return triggerUs;
}

void onEspNowCommand(const uint8_t *mac, const uint8_t *data, int size) {
  const int64_t receivedUs = esp_timer_get_time();
  espnow::Command command{};
  if (size > 0 && espnow::decode(data, size, command) && dmxReady.load()) {
    const int64_t triggerUs = applyAsyncCommand(espNowAccepting, command.channel, command.value, receivedUs);
    if (triggerUs >= 0) {
      char line[96];
      snprintf(line, sizeof(line), "receiver_espnow,packet_received,%" PRId64 ",%" PRId64 ",%" PRId64 ",%u,%u",
               triggerUs, receivedUs, receivedUs - triggerUs, static_cast<unsigned>(command.channel),
               static_cast<unsigned>(command.value));
      timingLog.append(line);
    }
  } else if (size >= bridge_frames::fragmentHeader && dmxReady.load()) {
    const uint32_t nowMs = receivedUs / 1000;
    portENTER_CRITICAL(&channelsLock);
    if (espNowAccepting && espNowBridgeFrame.accept(mac, data, size, nowMs)) {
      applyFullFrameLocked(espNowBridgeFrame.values);
    }
    portEXIT_CRITICAL(&channelsLock);
  }
}

bool startEspNow() {
  if (espNowStarted) {
    return true;
  }
  esp_err_t result = esp_now_init();
  if (result == ESP_OK) {
    result = esp_now_register_recv_cb(onEspNowCommand);
    if (result == ESP_OK) {
      espNowStarted = true;
      return true;
    }
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_now_deinit());
  }
  Serial.printf("Could not start ESP-NOW receiver: %s\n", esp_err_to_name(result));
  return false;
}

void onMqttEvent(void *, esp_event_base_t, int32_t eventId, void *eventData) {
  const auto *event = static_cast<esp_mqtt_event_t *>(eventData);
  switch (eventId) {
    case MQTT_EVENT_CONNECTED:
      if (esp_mqtt_client_subscribe(event->client, mqttTopic, 1) < 0) {
        Serial.println("Could not subscribe to the MQTT command topic.");
        esp_mqtt_client_disconnect(event->client);
      }
      return;
    case MQTT_EVENT_SUBSCRIBED:
      if (event->data_len == 1 && static_cast<uint8_t>(event->data[0]) <= 1) {
        mqttConnected.store(true);
      } else {
        Serial.println("Broker did not grant the MQTT command subscription.");
      }
      return;
    case MQTT_EVENT_DISCONNECTED:
      mqttConnected.store(false);
      return;
    case MQTT_EVENT_ERROR:
      mqttConnected.store(false);
      Serial.println("MQTT error; check broker address, port, and credentials.");
      return;
    case MQTT_EVENT_DATA:
      break;
    default:
      return;
  }

  if (event->retain || event->current_data_offset != 0 ||
      event->topic_len != sizeof(mqttTopic) - 1 ||
      std::memcmp(event->topic, mqttTopic, sizeof(mqttTopic) - 1) != 0) {
    return;
  }
  if (event->data_len == bridge_frames::mqttSize && event->data_len == event->total_data_len &&
      !memcmp(event->data, bridge_frames::mqttPrefix, sizeof(bridge_frames::mqttPrefix))) {
    if (!dmxReady.load()) {
      Serial.println("Ignored MQTT frame: DMX transmitter is not ready.");
      return;
    }
    portENTER_CRITICAL(&channelsLock);
    if (mqttAccepting) {
      applyFullFrameLocked(reinterpret_cast<const uint8_t *>(event->data) + sizeof(bridge_frames::mqttPrefix));
    }
    portEXIT_CRITICAL(&channelsLock);
    return;
  }
  mqtt::Command command{};
  if (event->data_len != event->total_data_len ||
      !mqtt::parseCommand(event->data, event->data_len, DMX_PACKET_SIZE - 1, command)) {
    Serial.println("Ignored invalid MQTT command; expected JSON channel=1..512 and value=0..255.");
    return;
  }
  if (!dmxReady.load()) {
    Serial.println("Ignored MQTT command: DMX transmitter is not ready.");
    return;
  }

  applyAsyncCommand(mqttAccepting, command.channel, command.value);
}

bool startMqtt(const String &broker) {
  if (!mqttTopic[0] || strpbrk(mqttTopic, "+#\r\n")) {
    Serial.println("MQTT_TOPIC must be a nonempty command topic without wildcards or line breaks.");
    return false;
  }
  esp_mqtt_client_config_t config{};
  config.host = broker.c_str();
  config.port = 1883;
  config.transport = MQTT_TRANSPORT_OVER_TCP;
  config.username = mqtt_user[0] ? mqtt_user : nullptr;
  config.password = mqtt_password[0] ? mqtt_password : nullptr;
  config.network_timeout_ms = 1500;

  mqttClient = esp_mqtt_client_init(&config);
  if (!mqttClient) {
    Serial.println("Could not initialize MQTT client.");
    return false;
  }
  esp_err_t result = esp_mqtt_client_register_event(mqttClient, MQTT_EVENT_ANY, onMqttEvent, nullptr);
  if (result == ESP_OK) {
    result = esp_mqtt_client_start(mqttClient);
  }
  if (result != ESP_OK) {
    Serial.printf("Could not start MQTT client: %s\n", esp_err_to_name(result));
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_mqtt_client_destroy(mqttClient));
    mqttClient = nullptr;
    return false;
  }
  return true;
}

void sendInputMode() {
  const char *body;
  switch (inputMode) {
    case InputMode::http: body = "{\"input\":\"http\"}"; break;
    case InputMode::artnet: body = "{\"input\":\"artnet\"}"; break;
    case InputMode::mqtt:
      server.sendHeader("X-DMX-MQTT-Topic", mqttTopic);
      body = mqttConnected.load() ? "{\"input\":\"mqtt\",\"connected\":true}"
                                  : "{\"input\":\"mqtt\",\"connected\":false}";
      break;
    case InputMode::espnow: {
      char response[80];
      const String mac = WiFi.macAddress();
      snprintf(response, sizeof(response), "{\"input\":\"espnow\",\"mac\":\"%s\",\"channel\":%d}",
               mac.c_str(), WiFi.channel());
      server.send(200, "application/json", response);
      return;
    }
  }
  server.send(200, "application/json", body);
}

const char *selectInputMode(InputMode requested) {
  // Clear stale triggers even when HTTP prepares the already active mode.
  portENTER_CRITICAL(&channelsLock);
  pendingTriggerUs = -1;
  portEXIT_CRITICAL(&channelsLock);
  if (requested != inputMode) {
    if (requested == InputMode::artnet) {
      if (!artnetUdp.begin(artnet::port)) {
        artnetUdp.stop();
        Serial.println("Could not listen for Art-Net on UDP port 6454.");
        return "Could not start Art-Net receiver";
      }
      lastArtNetSequence = 0;
      lastArtNetReceivedUs = -1;
      shownArtNetAgeSeconds = -1;
    } else if (requested == InputMode::mqtt) {
      const String broker = dmx_node::benchmarkBroker();
      if (broker.isEmpty()) {
        return "MQTT broker is not configured in system.conf";
      }
      if (!startMqtt(broker)) {
        return "Could not start MQTT client";
      }
    } else if (requested == InputMode::espnow && !startEspNow()) {
      return "Could not start ESP-NOW receiver";
    }

    portENTER_CRITICAL(&channelsLock);
    mqttAccepting = false;
    espNowAccepting = false;
    pendingCommandDisplay = {};
    pendingFullFrameDisplay = false;
    espNowBridgeFrame.reset();
    portEXIT_CRITICAL(&channelsLock);

    if (inputMode == InputMode::artnet) {
      artnetUdp.stop();
    } else if (inputMode == InputMode::mqtt) {
      ESP_ERROR_CHECK_WITHOUT_ABORT(esp_mqtt_client_destroy(mqttClient));
      mqttClient = nullptr;
      mqttConnected.store(false);
    }
    if (requested == InputMode::mqtt || requested == InputMode::espnow) {
      portENTER_CRITICAL(&channelsLock);
      mqttAccepting = requested == InputMode::mqtt;
      espNowAccepting = requested == InputMode::espnow;
      portEXIT_CRITICAL(&channelsLock);
    }
    inputMode = requested;
    showInputMode();
  }
  return nullptr;
}

void setInputMode() {
  const String input = server.arg("input");
  if (server.args() != 1 ||
      (input != "http" && input != "artnet" && input != "mqtt" && input != "espnow")) {
    server.send(400, "text/plain", "Expected input=http, artnet, mqtt, or espnow\n");
    return;
  }
  const InputMode requested = input == "espnow" ? InputMode::espnow
                            : input == "mqtt" ? InputMode::mqtt
                            : input == "artnet" ? InputMode::artnet : InputMode::http;
  if (const char *error = selectInputMode(requested)) {
    server.send(503, "text/plain", String(error) + '\n');
    return;
  }
  sendInputMode();
}

void cycleInputMode() {
  InputMode next = InputMode::http;
  switch (inputMode) {
    case InputMode::http: next = InputMode::artnet; break;
    case InputMode::artnet: next = InputMode::mqtt; break;
    case InputMode::mqtt: next = InputMode::espnow; break;
    case InputMode::espnow: break;
  }
  if (const char *error = selectInputMode(next)) {
    Serial.println(error);
    if (displayReady) {
      display.fillRect(0, 102, display.width(), display.height() - 102, TFT_BLACK);
      display.setCursor(8, 106);
      display.print("Mode change failed");
    }
  }
}

void receiveArtNet() {
  uint8_t packet[artnet::headerSize + artnet::maxSlots];
  for (int i = 0; i < 4; ++i) {
    const int size = artnetUdp.parsePacket();
    if (size <= 0) {
      return;
    }
    if (static_cast<size_t>(size) > sizeof(packet)) {
      artnetUdp.flush();
      continue;
    }
    if (artnetUdp.read(packet, size) != size) {
      Serial.println("Could not read the complete Art-Net datagram.");
      artnetUdp.flush();
      continue;
    }
    const auto frame = artnet::parse(packet, size);
    if (!frame.count || !dmxReady.load()) {
      continue;
    }
    const IPAddress sender = artnetUdp.remoteIP();
    const unsigned long now = millis();
    if (sender == artnetSender && now - lastArtNetTime < 2500 &&
        !artnet::isNewSequence(lastArtNetSequence, frame.sequence)) {
      continue;
    }
    artnetSender = sender;
    lastArtNetSequence = frame.sequence;
    lastArtNetTime = now;
    lastArtNetReceivedUs = esp_timer_get_time();

    portENTER_CRITICAL(&channelsLock);
    pendingDmxTriggerUs = -1;
    memcpy(channels + 1, frame.slots, frame.count);
    memset(channels + 1 + frame.count, 0, artnet::maxSlots - frame.count);
    portEXIT_CRITICAL(&channelsLock);

  }
}
}  // namespace

void runReceiver();

void startReceiver() {
  // The SDK otherwise sends runtime logs to UART0, which now carries DMX.
  Serial.setDebugOutput(true);
  esp_log_set_vprintf(logToUsb);

  displayReady = M5.getDisplayCount() > 0;
  if (displayReady) {
    display.setRotation(1);
    display.fillScreen(TFT_BLACK);
    display.setTextSize(2);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    showInputMode();
  } else {
    Serial.println("Could not initialize the StickS3 display.");
  }

  pinMode(triggerPin, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(triggerPin), captureTrigger, RISING);

  dmx_config_t config = DMX_CONFIG_DEFAULT;
  if (!dmx_driver_install(dmxPort, &config, nullptr, 0)) {
    Serial.println("Could not install the DMX driver.");
  } else if (!dmx_set_pin(dmxPort, txPin, rxPin, enablePin)) {
    Serial.println("Could not configure the DMX pins.");
  } else if (xTaskCreate(transmitDmx, "dmx", 4096, nullptr, 2, nullptr) != pdPASS) {
    Serial.println("Could not start the DMX task.");
  }

  dmx_node::disableWifiSleep();
  showWifiStatus("Connecting...");
  Serial.println("Connecting to Wi-Fi...");
  server.on("/", HTTP_GET, [] { server.send_P(200, PSTR("text/html; charset=utf-8"), controlPage); });
  server.on("/dmx", HTTP_PUT, setChannel);
  server.on("/dmx-frame", HTTP_PUT, setFullFrame);
  server.on("/mode", HTTP_GET, sendInputMode);
  server.on("/mode", HTTP_PUT, setInputMode);
  server.on("/timing-log", HTTP_GET, [] { timingLog.serve(server); });
  server.begin();
  if (!dmx_node::startWorker([](void *) { for (;;) runReceiver(); }, "dmx-receiver")) {
    server.stop();
    showWifiStatus("Task failed");
  }
}

void runReceiver() {
  M5.update();
  if (M5.BtnA.wasPressed()) cycleInputMode();
  if (displayReady) dmx_node::drawBattery();
  static bool wasConnected = false;
  static IPAddress lastIp;
  static unsigned long lastWifiNotice = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected) {
    const IPAddress ip = WiFi.localIP();
    if (!wasConnected || ip != lastIp) {
      lastIp = ip;
      showWifiStatus("Wi-Fi connected", &ip);
      Serial.print("DMX HTTP address: http://");
      Serial.println(ip);
    }
    server.handleClient();
    if (inputMode == InputMode::artnet) {
      receiveArtNet();
    } else if (inputMode == InputMode::mqtt || inputMode == InputMode::espnow) {
      portENTER_CRITICAL(&channelsLock);
      const auto command = pendingCommandDisplay;
      pendingCommandDisplay = {};
      const bool fullFrame = pendingFullFrameDisplay;
      pendingFullFrameDisplay = false;
      portEXIT_CRITICAL(&channelsLock);
      if (fullFrame) {
        showFullFrame();
      } else if (command.channel) {
        showLastCommand(command.channel, command.value);
      }
    }
  } else if (wasConnected || millis() - lastWifiNotice >= 15000) {
    if (wasConnected) {
      showWifiStatus("Wi-Fi offline");
    }
    Serial.println("Waiting for Wi-Fi. Check your 2.4 GHz network and credentials.");
    lastWifiNotice = millis();
  }
  if (inputMode == InputMode::artnet) showArtNetAge();
  wasConnected = connected;
  delay(2);
}
