#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

// This oscillator has no platform dependencies, allocation or locks. One
// instance is owned by the audio callback, and a separate instance can render
// offline PCM.
namespace pearl {
struct SoundParameters {
  std::atomic<float> speed{0}, throttle{0}, surface{0}, passing{0}, pitch{1},
      pan{0};
};

class SoundGenerator {
  float phase_ = 0, passPhase_ = 0, filtered_ = 0, wind_ = 0;
  uint32_t noise_ = 0x921af37u;

public:
  void sample(float speed, float throttle, float surface, float passing,
              float pitch, float pan, float &left, float &right) {
    constexpr float rate = 48000.f, tau = 6.28318530718f;
    speed = std::clamp(std::abs(speed), 0.f, 45.f);
    throttle = std::clamp(throttle, 0.f, 1.f);
    float hz = 39.f + speed * 1.8f + throttle * 29.f;
    phase_ += tau * hz / rate;
    if (phase_ > tau)
      phase_ -= tau;
    passPhase_ += tau * (72.f * pitch) / rate;
    if (passPhase_ > tau)
      passPhase_ -= tau;
    noise_ ^= noise_ << 13;
    noise_ ^= noise_ >> 17;
    noise_ ^= noise_ << 5;
    float white = float(int32_t(noise_)) / 2147483648.f;
    filtered_ += .055f * (white - filtered_);
    wind_ += .006f * (white - wind_);
    // Quiet, muted engine fundamentals, road texture and air noise.
    float motor = (.58f * std::sin(phase_) + .25f * std::sin(2 * phase_) +
                   .12f * std::sin(3 * phase_)) *
                  (.012f + .009f * throttle);
    float road =
        filtered_ * std::min(speed / 24.f, 1.f) * (.015f + .013f * surface);
    float wind = wind_ * std::min(speed / 30.f, 1.f) * .035f;
    float pass = std::sin(passPhase_) * passing * .008f;
    left = motor + road + wind + pass * (1.f - pan) * .5f;
    right = motor + road + wind + pass * (1.f + pan) * .5f;
  }
};
} // namespace pearl
