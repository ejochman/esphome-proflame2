#include "esphome/core/log.h"
#include "esphome/core/helpers.h"
#include "proflame2_lights.h"

namespace esphome {
namespace proflame2 {

static const char *const TAG = "proflame2.light";

// Proflame 2 lights use a light level from 0 to 6, where 0 means fully off.
static const int LIGHT_MAX_LEVEL = 6;  // Maximum light level for Proflame 2

void Proflame2BaseLight::setup() {
  this->parent_->register_listener(this->function_, [this](Proflame2State *state) {
    uint8_t light_level = 0;

    switch (this->function_) {
      case Proflame2Function::LIGHT:
        light_level = this->parent_->get_light_brightness();
        break;
      case Proflame2Function::FLAME:
        light_level = this->parent_->get_flame_height();
        break;
      default:
        ESP_LOGE(TAG, "Proflame2Light: Function mismatch, can't read light level for %s",
                 to_string(this->function_).c_str());
        return;
    }

    auto call = this->state_->make_call();
    if (!this->parent_->is_on() || light_level == 0) {
      if (this->brightness_ == 0 && !this->state_->remote_values.is_on()) {
        return;
      }
      this->brightness_ = 0;
      call.set_state(false);
      call.set_brightness(0);
      call.perform();
      return;
    }

    if (light_level == this->brightness_ && this->state_->remote_values.is_on()) {
      return;  // No change in brightness, nothing to do
    }

    float bri = remap<float, uint8_t>(light_level, 0, LIGHT_MAX_LEVEL, 0.0f, 1.0f);
    ESP_LOGV(TAG, "Proflame2%s: Received state update: Light Level=%d, ESPHome Value=%f",
             to_string(this->function_).c_str(), light_level, bri);
    this->brightness_ = light_level;
    call.set_state(true);
    call.set_brightness(bri);
    call.perform();
  });
}

void Proflame2BaseLight::dump_config() { ESP_LOGCONFIG(TAG, "Proflame2 %s:", to_string(this->function_).c_str()); }

void Proflame2BaseLight::write_state(light::LightState *state) {
  float brightness;
  state->current_values_as_brightness(&brightness);

  // Remap the brightness from ESPHome's 0.0-1.0 range to Proflame 2's 0-6 range
  // with only 0.0 explicitly meaning fully off.
  uint8_t bri = 0;
  if (brightness != 0.0)
    bri = remap<uint8_t, float>(brightness, 0.0f, 1.0f, 1, LIGHT_MAX_LEVEL);

  // If the brightness is unchanged, there's no need to update
  if (bri == this->brightness_)
    return;

  this->brightness_ = bri;

  switch (this->function_) {
    case Proflame2Function::LIGHT:
      this->parent_->set_light_brightness(bri);
      ESP_LOGV(TAG, "Proflame2Light: Writing state: Light Level=%d, ESPHome Value=%f", bri, brightness);
      break;
    case Proflame2Function::FLAME:
      this->parent_->set_flame_height(bri);
      ESP_LOGV(TAG, "Proflame2Flame: Writing state: Flame Height=%d, ESPHome Value=%f", bri, brightness);
      break;
    default:
      return;
  }
}

}  // namespace proflame2
}  // namespace esphome
