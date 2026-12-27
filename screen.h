// Draws Lilush's eyes on the second CPU core so sound and Wi-Fi are never kept waiting.
#pragma once
#include <atomic>
#include <cstring>
#include "extras.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esphome/components/st7789v/st7789v.h"
namespace lilush {
// The panel is 135x240 in portrait; the picture is 240x135 in landscape.
static constexpr int PW = 135, PH = 240;
struct PanelBuffer : public esphome::display::DisplayBuffer {
  static uint8_t *of(esphome::display::DisplayBuffer *d) { return d->*(&PanelBuffer::buffer_); }
};
class Screen {
 public:
  void setup() {
    if (this->task_ != nullptr) return;
    this->frame_ = (uint8_t *) heap_caps_malloc(PW * PH * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (this->frame_ == nullptr) return;
    if (xTaskCreatePinnedToCore(Screen::run, "eyes", 6144, this, 1, &this->task_, 0) != pdPASS) this->task_ = nullptr;
  }
  // Called from the main loop. True when a finished picture is waiting.
  bool ready() const { return this->task_ != nullptr && this->ready_.load(std::memory_order_acquire); }
  // Copies the finished picture to the panel buffer and asks for the next one.
  void swap(esphome::st7789v::ST7789V *lcd, int mood, uint32_t ms, float battery, bool flip, int look) {
    uint8_t *to = PanelBuffer::of(lcd);
    if (to == nullptr) return;
    memcpy(to, this->frame_, PW * PH * 2);
    this->mood_ = mood; this->ms_ = ms; this->battery_ = battery; this->flip_ = flip; this->look_ = look;
    this->ready_.store(false, std::memory_order_release);
    xTaskNotifyGive(this->task_);
  }
 protected:
  static void run(void *arg) {
    auto *self = static_cast<Screen *>(arg);
    while (true) {
      self->render();
      self->ready_.store(true, std::memory_order_release);
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
  void put(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    const int px = this->flip_ ? y : PW - 1 - y, py = this->flip_ ? PH - 1 - x : x;
    uint8_t *p = this->frame_ + (px + py * PW) * 2;
    p[0] = uint8_t((r & 0xF8) | (g >> 5));
    p[1] = uint8_t(((g & 0x1C) << 3) | (b >> 3));
  }
  void box(int x0, int y0, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) this->put(x, y, r, g, b);
  }
  void render() {
    this->box(0, 0, PH, PW, 24, 12, 34);
    face.set_look(this->look_);
    face.step(this->mood_, this->ms_);
    face.draw([this](int x, int y, uint8_t r, uint8_t g, uint8_t b) { this->put(x, y, r, g, b); }, this->mood_, this->ms_);
    extras.draw([this](int x, int y, uint8_t r, uint8_t g, uint8_t b) { this->put(x, y, r, g, b); }, this->mood_, this->ms_, this->battery_);
  }
  TaskHandle_t task_{nullptr};
  uint8_t *frame_{nullptr};
  std::atomic<bool> ready_{false};
  int mood_{OFFLINE}, look_{0};
  uint32_t ms_{0};
  float battery_{NAN};
  bool flip_{false};
};
inline Screen screen;
}
