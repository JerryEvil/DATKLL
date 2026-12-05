// audio_i2s.cpp — Hiện thực bộ tổng hợp âm thanh I2S cho thắng, thua và nhịp quay.

#include "audio_i2s.h"

#include <math.h>
#include <string.h>

namespace slot {
namespace {

constexpr float kTwoPi = 6.283185307f;
constexpr uint16_t kChunkFrames = 128;

struct Note {
  uint16_t freq_hz;
  uint16_t duration_ms;
};

constexpr Note kWinNotes[] = {
    {523, 110},
    {659, 110},
    {784, 110},
    {1047, 170},
    {0, 45},
    {784, 95},
    {1047, 320},
};

constexpr Note kLoseNotes[] = {
    {330, 150},
    {0, 35},
    {262, 260},
};

constexpr Note kTickNotes[] = {
    {950, 18},
};

}  // namespace

bool AudioI2s::begin() {
  i2s_.setPins(pins::kI2sBclk, pins::kI2sLrc, pins::kI2sDin);
  if (!i2s_.begin(I2S_MODE_STD, audio::kSampleRate, I2S_DATA_BIT_WIDTH_16BIT,
                  I2S_SLOT_MODE_STEREO)) {
    ready_ = false;
    return false;
  }
  ready_ = true;
  writeSilence(24);
  if (task_handle_ == nullptr) {
    xTaskCreate(taskEntry, "audio_i2s", 3072, this, 1, &task_handle_);
  }
  return true;
}

void AudioI2s::enqueue(SoundId sound) {
  if (!ready_) {
    return;
  }
  pending_sound_ = sound;
  cmd_seq_ = cmd_seq_ + 1u;
}

void AudioI2s::playWin() { enqueue(SoundId::kWin); }

void AudioI2s::playLose() { enqueue(SoundId::kLose); }

void AudioI2s::playTick() {
  if (!ready_) {
    return;
  }
  if (active_sound_ == SoundId::kWin || active_sound_ == SoundId::kLose) {
    return;
  }
  enqueue(SoundId::kTick);
}

void AudioI2s::stop() { enqueue(SoundId::kNone); }

uint8_t AudioI2s::adjustVolume(int8_t delta_pct) {
  int next = static_cast<int>(volume_pct_) + static_cast<int>(delta_pct);
  if (next < 0) {
    next = 0;
  } else if (next > static_cast<int>(audio::kMaxVolumePct)) {
    next = static_cast<int>(audio::kMaxVolumePct);
  }
  volume_pct_ = static_cast<uint8_t>(next);
  return volume_pct_;
}

void AudioI2s::taskEntry(void* arg) {
  static_cast<AudioI2s*>(arg)->taskLoop();
}

void AudioI2s::writeSilence(uint16_t duration_ms) {
  int16_t zeros[kChunkFrames * 2] = {};
  uint32_t remaining = (audio::kSampleRate * duration_ms) / 1000u;
  while (remaining > 0u) {
    const uint32_t frames = remaining > kChunkFrames ? kChunkFrames : remaining;
    i2s_.write(reinterpret_cast<const uint8_t*>(zeros), frames * 2u * sizeof(int16_t));
    remaining -= frames;
  }
}

void AudioI2s::playTone(uint16_t freq_hz, uint16_t duration_ms, uint32_t seq) {
  const uint32_t total_frames = (audio::kSampleRate * duration_ms) / 1000u;
  if (total_frames == 0u) {
    return;
  }
  const uint32_t ramp_frames = (audio::kSampleRate * 4u) / 1000u;
  const float phase_step = (freq_hz > 0u) ? (kTwoPi * freq_hz / float(audio::kSampleRate)) : 0.0f;
  float phase = 0.0f;
  int16_t pcm[kChunkFrames * 2];

  uint32_t pos = 0;
  while (pos < total_frames) {
    if (cmd_seq_ != seq) {
      return;
    }
    const uint32_t left = total_frames - pos;
    const uint32_t frames = left > kChunkFrames ? kChunkFrames : left;
    const float peak = 32767.0f * (float(volume_pct_) / 100.0f);

    if (freq_hz == 0u || peak <= 0.5f) {
      memset(pcm, 0, frames * 2u * sizeof(int16_t));
    } else {
      for (uint32_t i = 0; i < frames; ++i) {
        const uint32_t idx = pos + i;
        float env = 1.0f;
        if (ramp_frames > 0u) {
          if (idx < ramp_frames) {
            env = float(idx) / float(ramp_frames);
          } else if (total_frames - 1u - idx < ramp_frames) {
            env = float(total_frames - 1u - idx) / float(ramp_frames);
          }
        }
        const int16_t sample = static_cast<int16_t>(sinf(phase) * peak * env);
        pcm[i * 2u] = sample;
        pcm[i * 2u + 1u] = sample;
        phase += phase_step;
        if (phase >= kTwoPi) {
          phase -= kTwoPi;
        }
      }
    }
    i2s_.write(reinterpret_cast<const uint8_t*>(pcm), frames * 2u * sizeof(int16_t));
    pos += frames;
  }
}

void AudioI2s::taskLoop() {
  uint32_t seen_seq = 0;
  for (;;) {
    if (cmd_seq_ == seen_seq) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    seen_seq = cmd_seq_;
    const SoundId sound = pending_sound_;
    active_sound_ = sound;

    const Note* notes = nullptr;
    size_t count = 0;
    if (sound == SoundId::kWin) {
      notes = kWinNotes;
      count = sizeof(kWinNotes) / sizeof(kWinNotes[0]);
    } else if (sound == SoundId::kLose) {
      notes = kLoseNotes;
      count = sizeof(kLoseNotes) / sizeof(kLoseNotes[0]);
    } else if (sound == SoundId::kTick) {
      notes = kTickNotes;
      count = sizeof(kTickNotes) / sizeof(kTickNotes[0]);
    }

    for (size_t i = 0; i < count; ++i) {
      if (cmd_seq_ != seen_seq) {
        break;
      }
      playTone(notes[i].freq_hz, notes[i].duration_ms, seen_seq);
    }

    active_sound_ = SoundId::kNone;
    if (cmd_seq_ == seen_seq) {
      writeSilence(48);
    }
  }
}

}  // namespace slot
