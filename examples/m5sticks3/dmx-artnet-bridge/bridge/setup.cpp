// SPDX-FileCopyrightText: 2026 SebasAbt
// SPDX-License-Identifier: MIT
#undef start
#undef init

#include <WiFiUdp.h>
#include <esp_dmx.h>

// IoTempower stages this source as bridge/build/src/setup.h.
#include "../../artdmx.h"
#include "../../../common/battery_display.h"
#include "../../../common/runtime.h"
#if __has_include("../../target.h")
#include "../../target.h"
#else
#include "../../target.example.h"
#endif

namespace {
constexpr dmx_port_t dmxPort = DMX_NUM_0;
constexpr int rxPin = 44;
static_assert(sizeof(artnet::Frame) == DMX_PACKET_SIZE, "Expected 512 DMX channels");
static_assert(ARTNET_UNIVERSE >= 0 && ARTNET_UNIVERSE <= 0x7fff, "Invalid Art-Net universe");

bool displayReady = false;
IPAddress destination;

void showStatus(const char *text) {
    static const char *shown = "";
    if (strcmp(shown, text) == 0) return;
    shown = text;
    Serial.println(text);
    if (!displayReady) return;
    auto &display = M5.Display;
    display.fillRect(0, 80, display.width(), 22, TFT_BLACK);
    display.setCursor(8, 82);
    display.print(text);
}

void forwardFrames(void *) {
    WiFiUDP udp;
    artnet::Frame frame;
    artnet::Packet output;
    bool wasConnected = false;
    uint32_t lastSent = 0;
    bool forwarded = false;
    for (;;) {
        if (displayReady) dmx_node::drawBattery();
        const bool connected = WiFi.isConnected();
        if (connected != wasConnected && displayReady) {
            auto &display = M5.Display;
            display.fillRect(0, 54, display.width(), 22, TFT_BLACK);
            if (connected) {
                display.setCursor(8, 56);
                display.print(WiFi.localIP());
            }
        }
        if (!connected) {
            if (wasConnected) udp.stop();
            forwarded = false;
            showStatus("Waiting for Wi-Fi");
        }
        wasConnected = connected;

        dmx_packet_t packet{};
        const size_t size = dmx_receive_num(dmxPort, &packet, sizeof(frame), pdMS_TO_TICKS(40));
        if (!connected) continue;

        if (size == 0) {
            if (!forwarded || millis() - lastSent >= 1000) showStatus("Waiting for DMX");
        } else if (packet.err != DMX_OK || size != sizeof(frame) || packet.sc != DMX_SC ||
                   dmx_read(dmxPort, frame, sizeof(frame)) != sizeof(frame) ||
                   !artnet::encode(frame, ARTNET_UNIVERSE, output)) {
            showStatus("DMX frame rejected");
        } else if (!udp.beginPacket(destination, artnet::port) ||
                   udp.write(output, sizeof(output)) != sizeof(output) || !udp.endPacket()) {
            udp.stop();
            showStatus("Art-Net send failed");
        } else {
            lastSent = millis();
            forwarded = true;
            showStatus("Forwarding DMX");
        }
        taskYIELD();
    }
}
}

void iotempower_start() {
    displayReady = M5.getDisplayCount() > 0;
    if (displayReady) {
        auto &display = M5.Display;
        display.setRotation(1);
        display.fillScreen(TFT_BLACK);
        display.setTextColor(TFT_WHITE, TFT_BLACK);
        display.setTextSize(2);
        display.setCursor(8, 8);
        display.print("DMX bridge");
        display.setCursor(8, 32);
        display.printf("Art-Net U%d", ARTNET_UNIVERSE);
        dmx_node::drawBattery();
    }

    if (!destination.fromString(ARTNET_TARGET_IP) || destination[0] == 0 ||
        destination[0] == 127 || destination[0] >= 224 ||
        destination == IPAddress(192, 0, 2, 10)) {
        showStatus("Set target IP");
        return;
    }

    dmx_node::watchBattery(IN(sleep_mgr));

    dmx_config_t config = DMX_CONFIG_DEFAULT;
    if (!dmx_driver_install(dmxPort, &config, nullptr, 0)) {
        showStatus("DMX init failed");
        return;
    }
    if (!dmx_set_pin(dmxPort, DMX_PIN_NO_CHANGE, rxPin, DMX_PIN_NO_CHANGE)) {
        showStatus("DMX RX pin failed");
    } else {
        dmx_node::disableWifiSleep();
        if (dmx_node::startWorker(forwardFrames, "dmx-bridge")) return;
        showStatus("Bridge task failed");
    }
    if (!dmx_driver_delete(dmxPort)) Serial.println("Could not release the DMX driver.");
}
