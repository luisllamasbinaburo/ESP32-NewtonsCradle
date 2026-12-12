// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
//
// Adapted from ESP32-DrStrangePortal for NewtonsCradle.
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include "Config.h"
#include "Scene.h"

demo::Scene scene;
bool audioEnabled=false;
uint32_t lastHits=0;

uint16_t* strips[2] = {nullptr, nullptr};

int16_t offsetX = 0, offsetY = 0;
bool ready = false;

uint32_t lastFrameMs = 0;

uint32_t fpsFrames = 0, fpsStartMs = 0, fpsWorkUs = 0;

void showError(const char* message) {
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextColor(TFT_ORANGE);
    M5.Display.setCursor(4, 4);
    M5.Display.println(message);
    Serial.println(message);
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    audioEnabled=M5.Speaker.isEnabled();
    if (audioEnabled) M5.Speaker.setVolume(62);
    M5.Display.setRotation(config::Rotation);
    M5.Display.setBrightness(config::Brightness);
    M5.Display.fillScreen(TFT_BLACK);

    const int w = M5.Display.width(), h = M5.Display.height();
    const int renderW = w, renderH = w*135/240;
    if (renderH > h) { showError("Use landscape mode"); return; }
    offsetX = (w - renderW) / 2;
    offsetY = (h - renderH) / 2;

    if (!scene.begin(renderW, renderH)) { showError("Scene: not enough RAM"); return; }

    // Strip buffers must be in internal, DMA-capable RAM.
    const size_t stripBytes = size_t(renderW) * config::StripRows * sizeof(uint16_t);
    for (auto& s : strips) {
        s = static_cast<uint16_t*>(heap_caps_malloc(stripBytes, MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!s) { showError("Strips: not enough RAM"); return; }
    }

    Serial.printf("Scene %dx%d, renderer %u bytes, free heap %u\n", renderW, renderH,
                  unsigned(scene.memoryBytes()), unsigned(ESP.getFreeHeap()));
    ready = true;
    lastFrameMs = fpsStartMs = millis();
}

void pushFrame() {
    const int rows = scene.height();
    const int outW = scene.width();
    M5.Display.startWrite();
    int buffer = 0;
    for (int y = 0; y < rows; y += config::StripRows) {
        const int n = rows - y < config::StripRows ? rows - y : config::StripRows;
        uint16_t* strip = strips[buffer];
        buffer ^= 1;
        // Byte-swapped pixels go to the display as they are: no conversion on the way.
        scene.composeRows(y, n, strip, true);
        M5.Display.pushImageDMA(offsetX, offsetY + y, outW, n,
                                reinterpret_cast<const lgfx::swap565_t*>(strip));
    }
    M5.Display.waitDMA();
    M5.Display.endWrite();
}

void loop() {
    M5.update();
    if (!ready) { delay(100); return; }

    const uint32_t now = millis();
    const uint32_t dt = now - lastFrameMs;
    lastFrameMs = now;

    if (M5.BtnA.wasClicked()) scene.action();
    if (M5.BtnB.wasClicked()) scene.nextTheme();
    if (M5.BtnA.wasHold()) scene.togglePause();
    if (M5.Imu.isEnabled()) {
        float x=0,y=0,z=0;
        M5.Imu.getAccel(&x,&y,&z);
        scene.tilt(y,x);
    }

    const uint32_t workStart = micros();
    scene.update(dt);
    if (M5.BtnB.wasHold()) audioEnabled=!audioEnabled && M5.Speaker.isEnabled();
    if (lastHits!=scene.hits() && audioEnabled) M5.Speaker.tone(1920,12,0,true);
    lastHits=scene.hits();
    pushFrame();
    fpsWorkUs += micros() - workStart;

    if (config::PrintFps && ++fpsFrames == 60) {
        const uint32_t elapsed = millis() - fpsStartMs;
        Serial.printf("%.1f FPS, %.1f ms render+push per frame\n", 60000.0f / elapsed, fpsWorkUs / 60000.0f);
        fpsFrames = 0; fpsWorkUs = 0; fpsStartMs = millis();
    }

    const uint32_t spent = millis() - now;
    if (spent < config::MinFrameMs) delay(config::MinFrameMs - spent);
}
