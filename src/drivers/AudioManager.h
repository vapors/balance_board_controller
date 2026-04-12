#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#include <FS.h>
#include "core/ControllerState.h"
#include "core/EventBus.h"

constexpr size_t AUDIO_REQUEST_QUEUE_CAPACITY = 12;

enum class AudioCue : uint8_t {
  NONE = 0,
  UI_CLICK,
  UI_CONFIRM,
  UI_WARNING,
  MODE_GAME,
  MODE_GAMEPAD,
  MODE_HYBRID,
  MODE_DEMO,
  RESET_ARMING,
  RESET_TRIGGERED,
  BLE_CONNECTED,
  BLE_DISCONNECTED,
  DEMO_SCENE_0,
  DEMO_SCENE_1,
  DEMO_SCENE_2,
  DEMO_SCENE_3,
  GAME_START,
  GAME_OVER,
  GAME_SUCCESS,
  GAME_FAIL,
  GAME_SCORE,
  GAME_HIT,
  GAME_WARNING,
  BALANCE_CENTERED,
  BALANCE_DRIFT,
  BALANCE_EXTREME,
  BLE_SUBPROFILE_MENU_ENTER,
  BLE_SUBPROFILE_CHANGED,
};

struct AudioRequest {
  AudioCue cue = AudioCue::NONE;
  uint8_t priority = 0;
  bool interrupt = false;
  bool allowRepeat = false;
  float gain = 1.0f;

  AudioRequest() = default;
  AudioRequest(AudioCue c, uint8_t p, bool i, bool a, float g)
      : cue(c), priority(p), interrupt(i), allowRepeat(a), gain(g) {}
};

class AudioManager {
public:
  bool begin();
  void handleEvent(const Event& event);
  void update(uint32_t nowMs, const ControllerState& state);
  void playDemoCue(uint8_t cueIndex);
  bool enqueue(const AudioRequest& request);

  void requestStop();   // NEW
  void stopNow();       // NEW

private:
  struct WavInfo {
    uint32_t sampleRate = 0;
    uint16_t channels = 0;
    uint16_t bitsPerSample = 0;
    uint32_t dataOffset = 0;
    uint32_t dataSize = 0;
    
  };

  SemaphoreHandle_t queueMutex_ = nullptr;
  TaskHandle_t audioTaskHandle_ = nullptr;

  static void audioTaskEntry(void* param);
  void audioTaskLoop();
  bool dequeue(AudioRequest& out);

  void initI2S();
  void playTone(float freqHz, uint32_t durationMs, float gain, bool leftOnly = false, bool rightOnly = false);
  bool playWavFromFs(const char* path);
  bool parseWavHeader(File& file, WavInfo& info);
  void triggerCue(AudioCue cue, float gain);
  const char* cueToWav(AudioCue cue) const;

  bool ready_ = false;
  bool fsReady_ = false;
  volatile bool stopRequested_ = false;   // NEW
  AudioCue lastCue_ = AudioCue::NONE;
  uint32_t lastResetArmingToneMs_ = 0;

    bool bleSubprofileMenuActive_ = false;
  uint32_t bleSubprofileMenuEnteredMs_ = 0;

  AudioRequest queue_[AUDIO_REQUEST_QUEUE_CAPACITY];
  size_t queueHead_ = 0;
  size_t queueTail_ = 0;
  size_t queueCount_ = 0;

};