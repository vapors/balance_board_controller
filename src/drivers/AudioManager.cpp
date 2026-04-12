#include "drivers/AudioManager.h"

#include <Arduino.h>
#include <SPIFFS.h>
#include <driver/i2s.h>
#include <math.h>

#include "core/BoardConfig.h"

namespace {
uint32_t readLe32(const uint8_t* data) {
  return (uint32_t)data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

uint16_t readLe16(const uint8_t* data) {
  return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}
}  // namespace

void AudioManager::requestStop() {
  stopRequested_ = true;
}

void AudioManager::stopNow() {
  stopRequested_ = true;

  if (queueMutex_) {
    xSemaphoreTake(queueMutex_, portMAX_DELAY);
    queueHead_ = 0;
    queueTail_ = 0;
    queueCount_ = 0;
    xSemaphoreGive(queueMutex_);
  }

  i2s_zero_dma_buffer(I2S_NUM_0);
  lastCue_ = AudioCue::NONE;
}

bool AudioManager::begin() {
  initI2S();
  fsReady_ = SPIFFS.begin(true);
  queueMutex_ = xSemaphoreCreateMutex();
  ready_ = true;

  xTaskCreatePinnedToCore(
      audioTaskEntry,
      "AudioTask",
      4096,
      this,
      1,
      &audioTaskHandle_,
      1);

  return true;
}

bool AudioManager::enqueue(const AudioRequest& request) {
  if (!ready_ || request.cue == AudioCue::NONE) {
    return false;
  }

  if (queueMutex_) {
    xSemaphoreTake(queueMutex_, portMAX_DELAY);
  }

  if (!request.allowRepeat && request.cue == lastCue_) {
    if (queueMutex_) {
      xSemaphoreGive(queueMutex_);
    }
    return false;
  }

  if (request.interrupt) {
    stopRequested_ = true;
    queueHead_ = 0;
    queueTail_ = 0;
    queueCount_ = 0;
  }

  if (queueCount_ >= AUDIO_REQUEST_QUEUE_CAPACITY) {
    if (queueMutex_) {
      xSemaphoreGive(queueMutex_);
    }
    return false;
  }

  queue_[queueTail_] = request;
  queueTail_ = (queueTail_ + 1) % AUDIO_REQUEST_QUEUE_CAPACITY;
  ++queueCount_;

  if (queueMutex_) {
    xSemaphoreGive(queueMutex_);
  }
  return true;
}

bool AudioManager::dequeue(AudioRequest& out) {
  if (queueMutex_) {
    xSemaphoreTake(queueMutex_, portMAX_DELAY);
  }

  if (queueCount_ == 0) {
    if (queueMutex_) {
      xSemaphoreGive(queueMutex_);
    }
    return false;
  }

  out = queue_[queueHead_];
  queueHead_ = (queueHead_ + 1) % AUDIO_REQUEST_QUEUE_CAPACITY;
  --queueCount_;

  if (queueMutex_) {
    xSemaphoreGive(queueMutex_);
  }
  return true;
}

void AudioManager::handleEvent(const Event& event) {
  AudioRequest req;
  bool shouldEnqueue = false;

  switch (event.type) {
    case EventType::BLE_SUBPROFILE_MENU_ENTER:
      bleSubprofileMenuActive_ = true;
      bleSubprofileMenuEnteredMs_ = millis();
      req = AudioRequest(AudioCue::BLE_SUBPROFILE_MENU_ENTER, 7, true, true, 0.9f);
      shouldEnqueue = true;
      break;

    case EventType::BLE_SUBPROFILE_MENU_EXIT:
      bleSubprofileMenuActive_ = false;
      break;

    case EventType::BLE_SUBPROFILE_CHANGED:
      req = AudioRequest(AudioCue::BLE_SUBPROFILE_CHANGED, 5, false, true, 0.8f);
      shouldEnqueue = true;
      break;

    case EventType::BUTTON_DOWN:
      if (!bleSubprofileMenuActive_ && event.value != 99) {
        req = AudioRequest(AudioCue::UI_CLICK, 3, false, true, 0.7f);
        shouldEnqueue = true;
      }
      break;

    case EventType::TOUCH_DOWN:
      req = AudioRequest(AudioCue::UI_CONFIRM, 4, false, true, 0.75f);
      shouldEnqueue = true;
      break;

    case EventType::SHAKE:
      req = AudioRequest(AudioCue::GAME_HIT, 6, true, true, 0.9f);
      shouldEnqueue = true;
      break;

    case EventType::BLE_CONNECTED:
      req = AudioRequest(AudioCue::BLE_CONNECTED, 8, true, false, 0.8f);
      shouldEnqueue = true;
      break;


    case EventType::BLE_DISCONNECTED:
      req = AudioRequest(AudioCue::BLE_DISCONNECTED, 8, true, false, 0.8f);
      shouldEnqueue = true;
      break;

    case EventType::PROFILE_CHANGED:
      switch (static_cast<RuntimeProfile>(event.value)) {
        case RuntimeProfile::PROFILE_GAME:
          req = AudioRequest(AudioCue::MODE_GAME, 10, true, false, 1.0f);
          shouldEnqueue = true;
          break;
        case RuntimeProfile::PROFILE_GAMEPAD:
          req = AudioRequest(AudioCue::MODE_GAMEPAD, 10, true, false, 1.0f);
          shouldEnqueue = true;
          break;
        case RuntimeProfile::PROFILE_HYBRID:
          req = AudioRequest(AudioCue::MODE_HYBRID, 10, true, false, 1.0f);
          shouldEnqueue = true;
          break;
        case RuntimeProfile::PROFILE_DEMO:
          req = AudioRequest(AudioCue::MODE_DEMO, 10, true, false, 1.0f);
          shouldEnqueue = true;
          break;
      }
      break;

    case EventType::DEMO_SCENE_CHANGED:
      switch (event.value % 4) {
        case 0:
          req = AudioRequest(AudioCue::DEMO_SCENE_0, 5, false, true, 0.9f);
          break;
        case 1:
          req = AudioRequest(AudioCue::DEMO_SCENE_1, 5, false, true, 0.9f);
          break;
        case 2:
          req = AudioRequest(AudioCue::DEMO_SCENE_2, 5, false, true, 0.9f);
          break;
        default:
          req = AudioRequest(AudioCue::DEMO_SCENE_3, 5, false, true, 0.9f);
          break;
      }
      shouldEnqueue = true;
      break;

    default:
      break;
  }

  if (shouldEnqueue) {
    enqueue(req);
  }
}

void AudioManager::update(uint32_t nowMs, const ControllerState& state) {
  if (!ready_) {
    return;
  }

  if (state.resetArmed && (nowMs - lastResetArmingToneMs_) > 350) {
    lastResetArmingToneMs_ = nowMs;
    enqueue(AudioRequest(AudioCue::RESET_ARMING, 12, true, true, 0.8f));
  }
}

void AudioManager::playDemoCue(uint8_t cueIndex) {
  switch (cueIndex % 4) {
    case 0:
      enqueue(AudioRequest(AudioCue::DEMO_SCENE_0, 5, false, true, 0.9f));
      break;
    case 1:
      enqueue(AudioRequest(AudioCue::DEMO_SCENE_1, 5, false, true, 0.9f));
      break;
    case 2:
      enqueue(AudioRequest(AudioCue::DEMO_SCENE_2, 5, false, true, 0.9f));
      break;
    default:
      enqueue(AudioRequest(AudioCue::DEMO_SCENE_3, 5, false, true, 0.9f));
      break;
  }
}

void AudioManager::audioTaskEntry(void* param) {
  AudioManager* self = static_cast<AudioManager*>(param);
  self->audioTaskLoop();
}

void AudioManager::audioTaskLoop() {
  while (true) {
    AudioRequest req;
    if (dequeue(req)) {
      stopRequested_ = false;
      triggerCue(req.cue, req.gain);
      lastCue_ = req.cue;
      stopRequested_ = false;
    } else {
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
}

void AudioManager::initI2S() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = BoardConfig::AUDIO_SAMPLE_HZ;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;

  i2s_pin_config_t pins = {};
  pins.bck_io_num = BoardConfig::PIN_I2S_BCLK;
  pins.ws_io_num = BoardConfig::PIN_I2S_LRC;
  pins.data_out_num = BoardConfig::PIN_I2S_DOUT;
  pins.data_in_num = -1;

  i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr);
  i2s_set_pin(I2S_NUM_0, &pins);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void AudioManager::playTone(float freqHz, uint32_t durationMs, float gain, bool leftOnly, bool rightOnly) {
  i2s_set_clk(I2S_NUM_0, BoardConfig::AUDIO_SAMPLE_HZ, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);

  const int totalFrames = (BoardConfig::AUDIO_SAMPLE_HZ * durationMs) / 1000;
  int16_t buffer[128 * 2];
  int writtenFrames = 0;

  while (writtenFrames < totalFrames) {
    if (stopRequested_) {
      break;
    }

    const int frames = min(128, totalFrames - writtenFrames);
    for (int i = 0; i < frames; ++i) {
      const float t = float(writtenFrames + i) / float(BoardConfig::AUDIO_SAMPLE_HZ);

      const int16_t sample = (int16_t)(
          sinf(2.0f * PI * freqHz * t) *
          gain *
          BoardConfig::AUDIO_MASTER_GAIN *
          28000.0f);

      buffer[2 * i + 0] = rightOnly ? 0 : sample;
      buffer[2 * i + 1] = leftOnly ? 0 : sample;
    }

    size_t bytesWritten = 0;
    i2s_write(I2S_NUM_0, buffer, frames * 2 * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
    writtenFrames += frames;
  }

  i2s_zero_dma_buffer(I2S_NUM_0);
}

bool AudioManager::parseWavHeader(File& file, WavInfo& info) {
  uint8_t header[12];
  if (file.read(header, sizeof(header)) != (int)sizeof(header)) {
    return false;
  }

  if (memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
    return false;
  }

  bool gotFmt = false;
  bool gotData = false;

  while (file.available()) {
    uint8_t chunkHeader[8];
    if (file.read(chunkHeader, sizeof(chunkHeader)) != (int)sizeof(chunkHeader)) {
      break;
    }

    const uint32_t chunkSize = readLe32(chunkHeader + 4);

    if (memcmp(chunkHeader, "fmt ", 4) == 0) {
      uint8_t fmt[16];
      if (chunkSize < sizeof(fmt) || file.read(fmt, sizeof(fmt)) != (int)sizeof(fmt)) {
        return false;
      }

      const uint16_t audioFormat = readLe16(fmt + 0);
      info.channels = readLe16(fmt + 2);
      info.sampleRate = readLe32(fmt + 4);
      info.bitsPerSample = readLe16(fmt + 14);
      if (audioFormat != 1 || info.bitsPerSample != 16 || (info.channels != 1 && info.channels != 2)) {
        return false;
      }

      if (chunkSize > sizeof(fmt)) {
        file.seek(file.position() + (chunkSize - sizeof(fmt)));
      }
      gotFmt = true;
    } else if (memcmp(chunkHeader, "data", 4) == 0) {
      info.dataOffset = file.position();
      info.dataSize = chunkSize;
      file.seek(file.position() + chunkSize);
      gotData = true;
    } else {
      file.seek(file.position() + chunkSize);
    }

    if (gotFmt && gotData) {
      return true;
    }
  }

  return gotFmt && gotData;
}

bool AudioManager::playWavFromFs(const char* path) {
  if (!fsReady_ || path == nullptr) {
    return false;
  }

  File file = SPIFFS.open(path, FILE_READ);
  if (!file) {
    return false;
  }

  WavInfo info;
  if (!parseWavHeader(file, info)) {
    file.close();
    return false;
  }

  if (!file.seek(info.dataOffset)) {
    file.close();
    return false;
  }

  i2s_set_clk(I2S_NUM_0, info.sampleRate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);

  constexpr size_t kChunkBytes = 512;
  uint8_t raw[kChunkBytes];
  int16_t out[512];
  uint32_t remaining = info.dataSize;

  while (remaining > 0) {
    if (stopRequested_) {
      break;
    }

    const size_t want = remaining > kChunkBytes ? kChunkBytes : remaining;
    const size_t bytesRead = file.read(raw, want);
    if (bytesRead == 0) {
      break;
    }
    remaining -= bytesRead;

    size_t outSamples = 0;
    if (info.channels == 1) {
      const size_t inSamples = bytesRead / 2;
      const int16_t* mono = reinterpret_cast<const int16_t*>(raw);
      for (size_t i = 0; i < inSamples; ++i) {
        int16_t s = (int16_t)(mono[i] * BoardConfig::AUDIO_MASTER_GAIN);
        out[outSamples++] = s;
        out[outSamples++] = s;
      }
    } else {
      const int16_t* in = reinterpret_cast<const int16_t*>(raw);
      outSamples = bytesRead / 2;
      for (size_t i = 0; i < outSamples; ++i) {
        out[i] = (int16_t)(in[i] * BoardConfig::AUDIO_MASTER_GAIN);
      }
    }

    size_t bytesWritten = 0;
    i2s_write(I2S_NUM_0, out, outSamples * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
  }

  file.close();
  i2s_zero_dma_buffer(I2S_NUM_0);
  i2s_set_clk(I2S_NUM_0, BoardConfig::AUDIO_SAMPLE_HZ, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);
  return true;
}

const char* AudioManager::cueToWav(AudioCue cue) const {
  switch (cue) {
    case AudioCue::MODE_GAME: return BoardConfig::AUDIO_GAME_MODE;
    case AudioCue::MODE_GAMEPAD: return BoardConfig::AUDIO_GAMEPAD_MODE;
    case AudioCue::MODE_HYBRID: return BoardConfig::AUDIO_HYBRID_MODE;
    case AudioCue::MODE_DEMO: return BoardConfig::AUDIO_DEMO_MODE;
    case AudioCue::UI_CLICK: return BoardConfig::AUDIO_UI_CLICK;
    case AudioCue::UI_CONFIRM: return BoardConfig::AUDIO_UI_CONFIRM;
    case AudioCue::UI_WARNING: return BoardConfig::AUDIO_UI_WARNING;
    case AudioCue::BLE_CONNECTED: return BoardConfig::AUDIO_BLE_CONNECTED;
    case AudioCue::BLE_DISCONNECTED: return BoardConfig::AUDIO_BLE_DISCONNECTED;
    case AudioCue::RESET_ARMING: return BoardConfig::AUDIO_RESET_ARMING;
    case AudioCue::RESET_TRIGGERED: return BoardConfig::AUDIO_RESET_TRIGGERED;
    case AudioCue::DEMO_SCENE_0: return BoardConfig::AUDIO_DEMO_SCENE_0;
    case AudioCue::DEMO_SCENE_1: return BoardConfig::AUDIO_DEMO_SCENE_1;
    case AudioCue::DEMO_SCENE_2: return BoardConfig::AUDIO_DEMO_SCENE_2;
    case AudioCue::DEMO_SCENE_3: return BoardConfig::AUDIO_DEMO_SCENE_3;
    case AudioCue::GAME_START: return BoardConfig::AUDIO_GAME_START;
    case AudioCue::GAME_OVER: return BoardConfig::AUDIO_GAME_OVER;
    case AudioCue::GAME_SUCCESS: return BoardConfig::AUDIO_GAME_SUCCESS;
    case AudioCue::GAME_FAIL: return BoardConfig::AUDIO_GAME_FAIL;
    case AudioCue::GAME_SCORE: return BoardConfig::AUDIO_GAME_SCORE;
    case AudioCue::GAME_HIT: return BoardConfig::AUDIO_GAME_HIT;
    case AudioCue::GAME_WARNING: return BoardConfig::AUDIO_GAME_WARNING;
    case AudioCue::BLE_SUBPROFILE_MENU_ENTER: return BoardConfig::AUDIO_BLE_SUBPROFILE_MENU_ENTER;
    case AudioCue::BLE_SUBPROFILE_CHANGED: return BoardConfig::AUDIO_BLE_SUBPROFILE_CHANGED;
    default: return nullptr;
  }
}

void AudioManager::triggerCue(AudioCue cue, float gain) {
  switch (cue) {
    case AudioCue::UI_CLICK:
      if (!playWavFromFs(cueToWav(cue))) playTone(880.0f, 55, 0.18f * gain);
      break;

    case AudioCue::UI_CONFIRM:
      if (!playWavFromFs(cueToWav(cue))) playTone(660.0f, 65, 0.18f * gain);
      break;

    case AudioCue::UI_WARNING:
      if (!playWavFromFs(cueToWav(cue))) playTone(320.0f, 120, 0.20f * gain);
      break;

    case AudioCue::BLE_CONNECTED:
      if (!playWavFromFs(cueToWav(cue))) {
        playTone(740.0f, 70, 0.16f * gain);
        playTone(1040.0f, 90, 0.16f * gain);
      }
      break;
    case AudioCue::BLE_SUBPROFILE_MENU_ENTER:
      if (!playWavFromFs(cueToWav(cue))) {
        playTone(520.0f, 50, 0.16f * gain);
        playTone(780.0f, 70, 0.16f * gain);
      }
      break;

    case AudioCue::BLE_SUBPROFILE_CHANGED:
      if (!playWavFromFs(cueToWav(cue))) {
        playTone(760.0f, 35, 0.14f * gain);
        playTone(980.0f, 45, 0.14f * gain);
      }
      break;
      
    case AudioCue::BLE_DISCONNECTED:
      if (!playWavFromFs(cueToWav(cue))) playTone(360.0f, 100, 0.15f * gain);
      break;

    case AudioCue::RESET_ARMING:
      if (!playWavFromFs(cueToWav(cue))) playTone(220.0f, 90, 0.14f * gain);
      break;

    case AudioCue::RESET_TRIGGERED:
      if (!playWavFromFs(cueToWav(cue))) playTone(140.0f, 180, 0.22f * gain);
      break;

    case AudioCue::MODE_GAME:
      playTone(520.0f, 60, 0.18f * gain);
      playTone(640.0f, 70, 0.18f * gain);
      playWavFromFs(cueToWav(cue));
      break;

    case AudioCue::MODE_GAMEPAD:
      playTone(740.0f, 55, 0.18f * gain);
      playTone(980.0f, 75, 0.18f * gain);
      playWavFromFs(cueToWav(cue));
      break;

    case AudioCue::MODE_HYBRID:
      playTone(660.0f, 55, 0.18f * gain);
      playTone(880.0f, 55, 0.18f * gain);
      playTone(1040.0f, 75, 0.16f * gain);
      playWavFromFs(cueToWav(cue));
      break;

    case AudioCue::MODE_DEMO:
      playTone(440.0f, 60, 0.18f * gain);
      playTone(660.0f, 60, 0.18f * gain);
      playTone(880.0f, 80, 0.16f * gain);
      playWavFromFs(cueToWav(cue));
      break;

    case AudioCue::DEMO_SCENE_0:
    case AudioCue::DEMO_SCENE_1:
    case AudioCue::DEMO_SCENE_2:
    case AudioCue::DEMO_SCENE_3:
      if (!playWavFromFs(cueToWav(cue))) {
        playTone(520.0f + 80.0f * (static_cast<int>(cue) - static_cast<int>(AudioCue::DEMO_SCENE_0)), 150, 0.16f * gain);
      }
      break;

    case AudioCue::GAME_HIT:
      if (!playWavFromFs(cueToWav(cue))) playTone(240.0f, 120, 0.22f * gain);
      break;

    case AudioCue::GAME_SCORE:
      if (!playWavFromFs(cueToWav(cue))) {
        playTone(900.0f, 40, 0.14f * gain);
        playTone(1180.0f, 80, 0.16f * gain);
      }
      break;

    case AudioCue::GAME_WARNING:
      if (!playWavFromFs(cueToWav(cue))) playTone(280.0f, 150, 0.18f * gain);
      break;

    case AudioCue::GAME_START:
    case AudioCue::GAME_OVER:
    case AudioCue::GAME_SUCCESS:
    case AudioCue::GAME_FAIL:
    case AudioCue::BALANCE_CENTERED:
    case AudioCue::BALANCE_DRIFT:
    case AudioCue::BALANCE_EXTREME:
      if (!playWavFromFs(cueToWav(cue))) playTone(500.0f, 80, 0.12f * gain);
      break;

    case AudioCue::NONE:
    default:
      break;
  }
}