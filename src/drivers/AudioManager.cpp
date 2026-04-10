#include "AudioManager.h"
#include "../core/BoardConfig.h"
#include "driver/i2s.h"
#include <math.h>

bool AudioManager::begin() {
  ready_ = i2sInit();
  return ready_;
}

void AudioManager::update(uint32_t /*nowMs*/, const ControllerState& /*state*/) {
  // Reserved for queued playback or sample streaming later.
}

void AudioManager::handleEvent(const Event& event) {
  if (!ready_) {
    return;
  }

  if ((millis() - lastPlayMs_) < 25) {
    return;
  }
  lastPlayMs_ = millis();

  switch (event.type) {
    case EventType::TouchDown:
      playTone(660.0f, 40, 0.12f);
      break;
    case EventType::ButtonDown:
      playTone(880.0f, 55, 0.14f);
      break;
    case EventType::Shake:
      playTone(220.0f, 120, 0.16f);
      break;
    default:
      break;
  }
}

void AudioManager::stop() {
  if (!ready_) {
    return;
  }
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void AudioManager::playTone(float frequencyHz, uint16_t durationMs, float gain) {
  const int totalFrames = (BoardConfig::AUDIO_SAMPLE_HZ * durationMs) / 1000;
  int16_t buffer[128 * 2];
  int writtenFrames = 0;

  while (writtenFrames < totalFrames) {
    const int frames = min(128, totalFrames - writtenFrames);
    for (int i = 0; i < frames; ++i) {
      const float t = static_cast<float>(writtenFrames + i) / static_cast<float>(BoardConfig::AUDIO_SAMPLE_HZ);
      const int16_t sample = static_cast<int16_t>(sinf(2.0f * PI * frequencyHz * t) * gain * 28000.0f);
      buffer[2 * i] = sample;
      buffer[2 * i + 1] = sample;
    }
    size_t bytesWritten = 0;
    i2s_write(I2S_NUM_0, buffer, frames * 2 * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
    writtenFrames += frames;
  }
}

bool AudioManager::i2sInit() {
  i2s_config_t cfg = {};
  cfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = BoardConfig::AUDIO_SAMPLE_HZ;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = 6;
  cfg.dma_buf_len = 128;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
  cfg.fixed_mclk = 0;

  i2s_pin_config_t pins = {};
  pins.bck_io_num = BoardConfig::PIN_I2S_BCLK;
  pins.ws_io_num = BoardConfig::PIN_I2S_LRC;
  pins.data_out_num = BoardConfig::PIN_I2S_DOUT;
  pins.data_in_num = -1;

  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) {
    return false;
  }
  if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) {
    i2s_driver_uninstall(I2S_NUM_0);
    return false;
  }
  i2s_zero_dma_buffer(I2S_NUM_0);
  return true;
}
