#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <cJSON.h>
#include <esp_now.h>
#include <esp_timer.h>

#include "../common/battery_display.h"
#include "../common/runtime.h"
#include "control_page.h"
#include "../common/espnow_command.h"

#include <atomic>
#include <cinttypes>

#if __has_include("targets.h")
#include "targets.h"
#else
#include "targets.example.h"
#endif

#if __has_include("second_receiver.h")
#include "second_receiver.h"
#else
#define SECOND_RECEIVER_HOST ""
#define SECOND_DMX_CHANNEL 1
#define SECOND_DMX_ON_VALUE 255
#define SECOND_DMX_OFF_VALUE 0
#endif

namespace {
constexpr uint8_t triggerPin = 6;
constexpr uint16_t artnetPort = 6454;
constexpr char defaultMqttTopic[] = "sticks3/dmx/set";
enum class Protocol { http, artnet, mqtt, espnow };
WebServer web(80);

struct Target {
  const char *host;
  int channel;
  int onValue;
  int offValue;
  constexpr bool valid() const {
    return channel >= 1 && channel <= espnow::maxChannel &&
           onValue >= 0 && onValue <= 255 && offValue >= 0 && offValue <= 255;
  }
};
constexpr Target targets[] = {{RECEIVER_HOST, DMX_CHANNEL, DMX_ON_VALUE, DMX_OFF_VALUE},
                              {SECOND_RECEIVER_HOST, SECOND_DMX_CHANNEL,
                               SECOND_DMX_ON_VALUE, SECOND_DMX_OFF_VALUE}};
static_assert(targets[0].valid() && targets[1].valid(), "DMX channels must be 1..512 and values 0..255");

struct PreparedCommand {
  WiFiClient connection;
  HTTPClient http;
  WiFiUDP udp;
  IPAddress address;
  esp_now_peer_info_t peer{};
  String mqttTopic;
  char payload[40];
  uint8_t espNowPacket[espnow::packetSize];
};
bool displayReady = false;
std::atomic<int> espNowAck{-1};

void showStatus(const char *text) {
  if (!displayReady) {
    return;
  }
  auto &display = M5.Display;
  display.fillRect(0, 76, display.width(), display.height() - 76, TFT_BLACK);
  display.setCursor(8, 84);
  display.print(text);
}

const char *protocolName(Protocol protocol) {
  switch (protocol) {
    case Protocol::http: return "http";
    case Protocol::artnet: return "artnet";
    case Protocol::mqtt: return "mqtt";
    case Protocol::espnow: return "espnow";
  }
  return "";
}

void configureHttp(HTTPClient &http) {
  http.setConnectTimeout(1500);
  http.setTimeout(1500);
}

bool parsePeer(const cJSON *root, esp_now_peer_info_t &peer) {
  const auto *radioChannel = cJSON_GetObjectItemCaseSensitive(root, "channel");
  if (!cJSON_IsNumber(radioChannel) || radioChannel->valuedouble != WiFi.channel()) {
    Serial.println("ESP-NOW needs the sender and receiver on the same Wi-Fi channel.");
    return false;
  }
  const auto *mac = cJSON_GetObjectItemCaseSensitive(root, "mac");
  if (!cJSON_IsString(mac)) {
    return false;
  }
  const String text = mac->valuestring;
  if (text.length() != 17) {
    return false;
  }
  for (size_t i = 0; i < sizeof(peer.peer_addr); ++i) {
    const char high = text[i * 3];
    const char low = text[i * 3 + 1];
    if (!isxdigit(static_cast<unsigned char>(high)) || !isxdigit(static_cast<unsigned char>(low)) ||
        (i < sizeof(peer.peer_addr) - 1 && text[i * 3 + 2] != ':')) {
      return false;
    }
    const char octet[] = {high, low, '\0'};
    peer.peer_addr[i] = static_cast<uint8_t>(strtoul(octet, nullptr, 16));
  }
  peer.ifidx = WIFI_IF_STA;
  peer.channel = WiFi.channel();
  return (peer.peer_addr[0] & 1) == 0;
}

String describeReceiverHttpFailure(const char *request, int status) {
  String message = String(request) + ": ";
  if (status > 0) {
    return message + "HTTP " + status;
  }
  const String detail = HTTPClient::errorToString(status);
  message += String("HTTP client error ") + status;
  if (!detail.isEmpty()) message += String(" (") + detail + ")";
  return message;
}

bool setReceiverMode(Protocol protocol, PreparedCommand &command, String &error) {
  char path[24];
  snprintf(path, sizeof(path), "/mode?input=%s", protocolName(protocol));
  const unsigned long started = millis();
  bool selectMode = true;
  do {
    WiFiClient connection;
    HTTPClient http;
    configureHttp(http);
    const char *headers[] = {"X-DMX-MQTT-Topic"};
    http.collectHeaders(headers, 1);
    if (!http.begin(connection, command.address.toString(), 80, selectMode ? path : "/mode")) {
      error = "Could not prepare the /mode request.";
      return false;
    }
    const int status = selectMode ? http.PUT("") : http.GET();
    if (status != 200) {
      error = describeReceiverHttpFailure(selectMode ? "PUT /mode" : "GET /mode", status);
      return false;
    }
    const String body = http.getString();
    command.mqttTopic = http.header(headers[0]);
    http.end();
    cJSON *root = cJSON_Parse(body.c_str());
    const auto *input = cJSON_GetObjectItemCaseSensitive(root, "input");
    const bool correctMode = cJSON_IsString(input) && strcmp(input->valuestring, protocolName(protocol)) == 0;
    const bool ready = protocol != Protocol::mqtt ||
                       cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(root, "connected"));
    const bool usablePeer = protocol != Protocol::espnow || parsePeer(root, command.peer);
    cJSON_Delete(root);
    if (!correctMode) {
      error = "The /mode response did not confirm the requested mode.";
      return false;
    }
    if (!usablePeer) {
      error = "The /mode response did not provide a usable ESP-NOW peer.";
      return false;
    }
    if (ready) {
      return true;
    }
    selectMode = false;
    delay(100);
  } while (millis() - started < 5000);
  error = "Timed out waiting for the receiver's MQTT subscription.";
  return false;
}

void onEspNowSent(const uint8_t *, esp_now_send_status_t status) {
  espNowAck.store(status == ESP_NOW_SEND_SUCCESS ? 1 : 0);
}

bool prepareEspNow(const PreparedCommand *commands, size_t count) {
  esp_err_t result = esp_now_init();
  if (result == ESP_OK) {
    result = esp_now_register_send_cb(onEspNowSent);
    for (size_t i = 0; result == ESP_OK && i < count; ++i) {
      result = esp_now_add_peer(&commands[i].peer);
    }
    if (result == ESP_OK) {
      espNowAck.store(-1);
      return true;
    }
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_now_deinit());
  }
  Serial.printf("Could not prepare ESP-NOW peer: %s\n", esp_err_to_name(result));
  return false;
}

struct SendResult {
  bool ok;
  String message;
  int64_t receiver1HttpUs;
  SendResult(bool ok, const String &message, int64_t receiver1HttpUs = -1)
      : ok(ok), message(message), receiver1HttpUs(receiver1HttpUs) {}
};

SendResult sendCommand(Protocol protocol, bool lampOn, bool both) {
  if (WiFi.status() != WL_CONNECTED) {
    return {false, "Sender Wi-Fi is not connected."};
  }
  if (both && !targets[1].host[0]) {
    return {false, "Configure the second receiver first."};
  }
  const size_t count = both ? 2 : 1;
  PreparedCommand commands[2];
  String broker;
  WiFiClient brokerConnection;
  PubSubClient mqttClient(brokerConnection);

  for (size_t i = 0; i < count; ++i) {
    if (WiFi.hostByName(targets[i].host, commands[i].address) != 1) {
      return {false, i == 0 ? "Could not resolve receiver 1." : "Could not resolve receiver 2."};
    }
  }
  if (both && commands[0].address == commands[1].address) {
    return {false, "Configure two different receiver addresses."};
  }
  if (protocol == Protocol::mqtt) {
    broker = dmx_node::benchmarkBroker();
    if (broker.isEmpty()) {
      return {false, "Configure the sender MQTT broker first."};
    }
    char clientId[24];
    snprintf(clientId, sizeof(clientId), "dmx-sender-%012" PRIx64, ESP.getEfuseMac());
    if (!brokerConnection.connect(broker.c_str(), 1883, 1500)) {
      return {false, "Sender could not reach MQTT broker."};
    }
    mqttClient.setServer(broker.c_str(), 1883);
    mqttClient.setSocketTimeout(2);
    if (!mqttClient.connect(clientId, mqtt_user[0] ? mqtt_user : nullptr,
                            mqtt_password[0] ? mqtt_password : nullptr)) {
      Serial.printf("Sender MQTT connection failed: %d\n", mqttClient.state());
      return {false, "Sender could not connect to MQTT broker."};
    }
  }
  for (size_t i = 0; i < count; ++i) {
    auto &command = commands[i];
    const auto &target = targets[i];
    const int value = lampOn ? target.onValue : target.offValue;
    String modeError;
    if (!setReceiverMode(protocol, command, modeError)) {
      return {false, String(i == 0 ? "Receiver 1 mode selection failed: " : "Receiver 2 mode selection failed: ") +
                         modeError};
    }
    switch (protocol) {
      case Protocol::http:
        configureHttp(command.http);
        snprintf(command.payload, sizeof(command.payload), "/dmx?channel=%d&value=%d", target.channel, value);
        if (!command.http.begin(command.connection, command.address.toString(), 80, command.payload)) {
          return {false, "Could not prepare the HTTP command."};
        }
        break;
      case Protocol::artnet: {
        uint8_t packet[18 + 512] = {
            'A', 'r', 't', '-', 'N', 'e', 't', 0,
            0x00, 0x50, 0, 14, 0, 0, 0, 0, 2, 0};
        packet[18 + target.channel - 1] = static_cast<uint8_t>(value);
        if (!command.udp.beginPacket(command.address, artnetPort) ||
            command.udp.write(packet, sizeof(packet)) != sizeof(packet)) {
          return {false, "Could not prepare the Art-Net frame."};
        }
        break;
      }
      case Protocol::mqtt:
        if (command.mqttTopic.isEmpty()) {
          if (both) {
            return {false, "Both receivers need updated MQTT firmware for dual trials."};
          }
          command.mqttTopic = defaultMqttTopic;
        }
        snprintf(command.payload, sizeof(command.payload), "{\"channel\":%d,\"value\":%d}", target.channel, value);
        break;
      case Protocol::espnow:
        espnow::encode(command.espNowPacket, {static_cast<uint16_t>(target.channel), static_cast<uint8_t>(value)});
        break;
    }
  }
  if (both && protocol == Protocol::mqtt && commands[0].mqttTopic == commands[1].mqttTopic) {
    return {false, "Set a different MQTT_TOPIC on each receiver."};
  }
  if (protocol == Protocol::espnow && !prepareEspNow(commands, count)) {
    return {false, "Could not prepare the ESP-NOW peer(s)."};
  }

  int64_t sendUs[2] = {};
  int64_t receiver1HttpUs = -1;
  int results[2] = {};
  bool sent[2] = {};
  const int64_t startUs = esp_timer_get_time();
  if (lampOn) {
    digitalWrite(triggerPin, HIGH);
  }
  size_t attempted = 0;
  for (size_t i = 0; i < count; ++i) {
    auto &command = commands[i];
    sendUs[i] = esp_timer_get_time();
    switch (protocol) {
      case Protocol::http:
        results[i] = command.http.PUT("");
        if (i == 0) receiver1HttpUs = esp_timer_get_time() - sendUs[i];
        break;
      case Protocol::artnet: results[i] = command.udp.endPacket(); break;
      case Protocol::mqtt: results[i] = mqttClient.publish(command.mqttTopic.c_str(), command.payload, false); break;
      case Protocol::espnow:
        espNowAck.store(-1);
        results[i] = esp_now_send(command.peer.peer_addr, command.espNowPacket, sizeof(command.espNowPacket));
        break;
    }
    if (i == 0) {
      digitalWrite(triggerPin, LOW);
    }
    if (protocol == Protocol::espnow && results[i] == ESP_OK) {
      const unsigned long started = millis();
      while (espNowAck.load() == -1 && millis() - started < 500) {
        delay(1);
      }
      results[i] = espNowAck.load();
    } else if (protocol == Protocol::espnow) {
      Serial.printf("ESP-NOW send error: %s\n", esp_err_to_name(results[i]));
      results[i] = 0;
    }
    sent[i] = results[i] == (protocol == Protocol::http ? 204 : 1);
    ++attempted;
    if (!sent[i]) {
      break;
    }
  }
  if (protocol == Protocol::espnow) {
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_now_deinit());
  }
  for (size_t i = 0; i < attempted; ++i) {
    const auto &target = targets[i];
    Serial.printf("send,%" PRId64 ",%d,%d,%d,%s,%u,%" PRId64 "\n", sendUs[i], target.channel,
                  lampOn ? target.onValue : target.offValue, results[i], protocolName(protocol),
                  static_cast<unsigned>(i + 1), sendUs[i] - startUs);
  }
  if (protocol == Protocol::http && (!sent[0] || (both && !sent[1]))) {
    const size_t failed = sent[0] ? 1 : 0;
    String message = failed == 0 ? "Receiver 1: " : "Receiver 2 (receiver 1 accepted): ";
    message += describeReceiverHttpFailure("PUT /dmx", results[failed]);
    if (both && failed == 0) message += "; receiver 2 was not sent.";
    return {false, message};
  }
  if (!sent[0]) {
    return {false, both ? "Receiver 1 send failed; receiver 2 was not sent."
                        : "Receiver 1 send failed or was not acknowledged."};
  }
  if (both && !sent[1]) {
    return {false, "Receiver 1 was sent; receiver 2 failed or was not acknowledged."};
  }
  if (protocol == Protocol::http) {
    return {true, both ? "Both receivers accepted their HTTP command." : "HTTP command accepted by receiver.",
            receiver1HttpUs};
  }
  return {true, both ? "Both commands sent; fixture delivery not confirmed."
                     : "Sent; fixture delivery not confirmed."};
}

SendResult runCommand(Protocol protocol, bool lampOn, bool both = false) {
  const auto result = sendCommand(protocol, lampOn, both);
  Serial.println(result.message);
  showStatus(result.ok ? (lampOn ? "ON command sent" : "OFF command sent") : "Send failed");
  return result;
}

void handleSend() {
  const String protocol = web.arg("protocol");
  const String action = web.arg("action");
  const String target = web.arg("target");
  if (web.args() != (web.hasArg("target") ? 3 : 2) ||
      (protocol != "http" && protocol != "artnet" && protocol != "mqtt" && protocol != "espnow") ||
      (action != "on" && action != "off") ||
      (web.hasArg("target") && target != "first" && target != "both")) {
    web.send(400, "text/plain", "Expected protocol=http|artnet|mqtt|espnow, action=on|off, optional target=first|both");
    return;
  }
  const auto selected = protocol == "http" ? Protocol::http
                      : protocol == "artnet" ? Protocol::artnet
                      : protocol == "mqtt" ? Protocol::mqtt : Protocol::espnow;
  const auto result = runCommand(selected, action == "on", target == "both");
  if (result.receiver1HttpUs >= 0) {
    char duration[24];
    snprintf(duration, sizeof(duration), "%" PRId64, result.receiver1HttpUs);
    web.sendHeader("X-DMX-Receiver1-HTTP-Us", duration);
  }
  web.send(result.ok ? 200 : 502, "text/plain", result.message);
}
}

void runSender();

void startSender() {
  displayReady = M5.getDisplayCount() > 0;
  if (displayReady) {
    auto &display = M5.Display;
    display.setRotation(1);
    display.fillScreen(TFT_BLACK);
    display.setTextSize(2);
    display.setCursor(8, 8);
    display.println("DMX sender");
    display.println(" A: ON   B: OFF");
  } else {
    Serial.println("Could not initialize the StickS3 display.");
  }
  dmx_node::disableWifiSleep();
  web.on("/", HTTP_GET, [] { web.send_P(200, PSTR("text/html; charset=utf-8"), controlPage); });
  web.on("/send", HTTP_PUT, handleSend);
  web.begin();
  showStatus("Wi-Fi connecting");
  if (!dmx_node::startWorker([](void *) { for (;;) runSender(); }, "dmx-sender")) {
    web.stop();
    showStatus("Sender task failed");
  }
}

void runSender() {
  M5.update();
  if (displayReady) dmx_node::drawBattery();
  static bool wasConnected = false;
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected != wasConnected) {
    showStatus(connected ? "Wi-Fi connected" : "Wi-Fi disconnected");
    if (connected) {
      const String ip = WiFi.localIP().toString();
      Serial.printf("Sender web: http://%s/\n", ip.c_str());
      if (displayReady) {
        M5.Display.fillRect(0, 53, M5.Display.width(), 20, TFT_BLACK);
        M5.Display.setCursor(8, 54);
        M5.Display.print(ip);
      }
    } else if (displayReady) {
      M5.Display.fillRect(0, 53, M5.Display.width(), 20, TFT_BLACK);
    }
    wasConnected = connected;
  }
  if (connected) {
    web.handleClient();
  }
  if (M5.BtnA.wasPressed()) {
    runCommand(Protocol::http, true);
  } else if (M5.BtnB.wasPressed()) {
    runCommand(Protocol::http, false);
  }
  delay(5);
}
