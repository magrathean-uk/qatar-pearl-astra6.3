#pragma once
// Cabin acoustics for the player's Land Cruiser 300 (3.5 L twin turbo V6, 10 speed automatic).
// Portable C++20, header only. Two parts:
//   audio::Generator  original real-time synthesis. No allocation, locks or platform calls; block size independent.
//   SoundScene        maps the simulation (Motion pose, telemetry, traffic, mapped road surfaces, bridge decks) to an
//                     audio::State once per simulation step. Not for the audio thread.
// SoundParameters carries the latest State from the simulation thread to the audio callback (relaxed atomics).
// docs/Audio.md has the model, levels and measured figures.
#include "Motion.hpp"
#include "Pearl.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>

namespace pearl {
namespace audio {
constexpr float kRate = 48000.f, kTau = 6.28318530718f, kSoundSpeed = 343.f;
constexpr int kVoices = 3, kBlock = 32;
constexpr float kWheelbase = 2.85f;

// One nearby moving car as heard from the driver's seat.
struct Voice {
  uint32_t id = 0;     // stable while the car lives; 0 = empty slot
  float gain = 0;      // 0..1 distance attenuation (1 at 4 m and closer)
  float pan = 0;       // sine of the azimuth, -1 left .. +1 right
  float front = 1;     // cosine of the azimuth, +1 ahead .. -1 behind
  float doppler = 1;   // received / emitted frequency
  float speed = 0;     // the car's own speed, m/s
};

// Everything the generator needs, sampled once per simulation step.
struct State {
  float rpm = 750;     // engine speed
  float load = 0;      // accelerator position after the pedal filter, 0..1
  float speed = 0;     // player forward speed, m/s (sign ignored)
  float gear = 1;      // 1..10, -1 reverse; a change is a shift
  float surface = 0;   // 0 asphalt, .2 concrete, .55 paving stones, 1 loose ground
  float deck = 0;      // 1 on a bridge deck
  float overhead = 0;  // 0..1, a deck or roundabout span directly above
  float ceiling = 6;   // metres from the road to that span
  float joints = 0;    // running count of deck joints the front axle has crossed
  float hits = 0;      // running count of collisions
  float impact = 0;    // closing speed of the last collision, m/s
  float running = 1;   // 1 engine running, 0 off
  Voice traffic[kVoices];
};

// Component switches, used by tests and by ear.
enum Bus : uint32_t { Engine = 1, Road = 2, Wind = 4, Traffic = 8, Thump = 16, Echo = 32, All = 63 };

struct Rng {
  uint32_t s;
  float next() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return float(int32_t(s)) * (1.f / 2147483648.f);
  }
};

// Topology-preserving state variable filter (Simper). Coefficients are set per block.
struct Svf {
  float a1 = 0, a2 = 0, a3 = 0, k = 1, ic1 = 0, ic2 = 0, lp = 0, bp = 0;
  void set(float hz, float q) {
    hz = std::clamp(hz, 10.f, kRate * .45f);
    float g = std::tan(3.14159265f * hz / kRate);
    k = 1.f / q;
    a1 = 1.f / (1.f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
  }
  void run(float x) {
    float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2 * v1 - ic1;
    ic2 = 2 * v2 - ic2;
    lp = v2;
    bp = v1;
  }
  float low(float x) { run(x); return lp; }
  float band(float x) { run(x); return bp * k; }  // unity gain at the centre
};

inline float onePole(float hz) { return 1.f - std::exp(-kTau * hz / kRate); }
inline float approach(float cur, float target, float seconds) {
  return cur + (target - cur) * (1.f - std::exp(-float(kBlock) / (kRate * seconds)));
}
// Second order low pass magnitude, the cabin's transmission loss for engine harmonics.
inline float lowPassGain(float f, float fc) { float r = f / fc; return 1.f / std::sqrt(1.f + r * r * r * r); }
// Gain ramped linearly across one block so level changes never step.
struct Ramp {
  float cur = 0, step = 0;
  void to(float target) { step = (target - cur) / kBlock; }
  float tick() { return cur += step; }
};

class Generator {
 public:
  uint32_t buses = All;
  float master = 2.f;  // +6 dB: town driving near -32 LUFS, motorway near -23 LUFS

  // Renders n stereo frames for the given State. Output depends only on the sequence of (State, sample position)
  // pairs, never on how the stream is cut into calls.
  void render(const State& s, float* left, float* right, size_t n) {
    for (size_t i = 0; i < n; ++i) {
      if (count_ % kBlock == 0) control(s);
      ++count_;
      frame(left[i], right[i]);
    }
  }

  // Legacy single-sample interface: speed m/s, throttle 0..1, surface roughness, one passing car (gain, doppler, pan).
  void sample(float speed, float throttle, float surface, float passing, float pitch, float pan, float& left,
              float& right) {
    State s;
    speed = std::abs(speed);
    s.speed = speed;
    s.load = std::clamp(throttle, 0.f, 1.f);
    s.rpm = std::max(750.f, speed * 60.f);
    s.gear = 1 + std::min(9.f, std::floor(speed / 4.f));
    s.surface = surface;
    s.traffic[0] = {1, std::clamp(passing, 0.f, 1.f), std::clamp(pan, -1.f, 1.f), 1, std::clamp(pitch, .75f, 1.25f), 12};
    render(s, &left, &right, 1);
  }

 private:
  uint64_t count_ = 0;
  Rng rng_{0x921af37u}, rngL_{0x5bd1e995u}, rngR_{0x1b873593u}, rngC_{0x85ebca6bu};
  // smoothed controls
  float rpm_ = 750, load_ = 0, speed_ = 0, boost_ = 0, shift_ = 0, lift_ = 0, gear_ = 1, joints_ = 0, hits_ = 0;
  float surface_ = 0, deck_ = 0, overhead_ = 0, ceiling_ = 6, run_ = 1, gust_ = 0, gustTarget_ = 0, start_ = 0;
  bool first_ = true;
  // engine
  double cycle_ = 0;
  float cycleStep_ = 0, cycleStepTarget_ = 0, fireAmp_ = 1, lastFire_ = 0;
  float harm_[19]{}, harmTarget_[19]{};
  Svf combust_, intake_, turbo_, whoosh_;
  Ramp gCombust_, gTurbo_, gWhoosh_;
  // road
  Svf rumbleL_, rumbleR_, roarL_, roarR_, hollow_, thudBody_, thudClick_, crunch_;
  Ramp gRumble_, gRoar_, gHollow_, gPatter_;
  float patterPhase_ = 0, patterAmp_ = 1, patterRate_ = 0, bumpTimer_ = 0;
  float thumpQueue_[4]{}, thumpAmp_[4]{};
  float clickEnv_ = 0, crunchEnv_ = 0;
  // wind
  Svf windL_, windR_, hissL_, hissR_;
  Ramp gWind_, gHiss_;
  // traffic
  struct VoiceState {
    Voice now, next;
    bool swapping = false;
    float humPhase = 0, humStep = 0;
    Svf tyre, cabinL, cabinR;
    Ramp gl, gr, hum;
    float delay[64]{};
    int write = 0, itdL = 0, itdR = 0;
    Rng rng{1};
  } voice_[kVoices];
  // under-deck reflection
  static constexpr int kEcho = 4096;
  float echoL_[kEcho]{}, echoR_[kEcho]{};
  int echoW_ = 0, echoTapL_ = 1800, echoTapR_ = 1900;
  float echoLpL_ = 0, echoLpR_ = 0;
  Ramp gEcho_;
  float dcL_ = 0, dcR_ = 0, dcxL_ = 0, dcxR_ = 0;

  // ---- block rate ---------------------------------------------------------------------------------------------------
  void control(const State& s) {
    if (first_) {  // adopt the first state outright, so a fresh generator never sweeps from defaults
      first_ = false;
      rpm_ = std::clamp(s.rpm, 0.f, 7000.f);
      speed_ = std::abs(s.speed);
      gear_ = s.gear;
      joints_ = s.joints;
      hits_ = s.hits;
      surface_ = s.surface;
      deck_ = s.deck;
      run_ = s.running;
      for (int v = 0; v < kVoices; ++v) {
        voice_[v].now = s.traffic[v];
        voice_[v].rng.s = 0x9e3779b9u * uint32_t(v + 1);
      }
    }
    float speed = std::clamp(std::abs(s.speed), 0.f, 70.f);
    rpm_ = approach(rpm_, std::clamp(s.rpm, 0.f, 7000.f), .045f);  // pitch glides, never jumps
    speed_ = approach(speed_, speed, .03f);
    run_ = approach(run_, std::clamp(s.running, 0.f, 1.f), .35f);
    start_ = std::min(1.f, start_ + float(kBlock) / (kRate * .25f));  // 250 ms fade in from silence
    if (s.gear != gear_) {  // the shift: a short torque interruption, as the 10 speed box blends clutches
      shift_ = 1;
      gear_ = s.gear;
    }
    shift_ *= std::exp(-float(kBlock) / (kRate * .14f));
    float prevLoad = load_;
    float loadIn = std::clamp(s.load, 0.f, 1.f);
    load_ = approach(load_, loadIn, loadIn > load_ ? .06f : .1f);
    float rpmN = std::clamp((rpm_ - 700.f) / 4300.f, 0.f, 1.f);
    float effLoad = load_ * (1.f - .35f * shift_);
    // Twin turbo boost builds above ~1300 rpm with load; spools in ~.6 s, bleeds in ~.25 s.
    float boostTarget = effLoad * std::clamp((rpm_ - 1300.f) / 1700.f, 0.f, 1.f);
    boost_ = approach(boost_, boostTarget, boostTarget > boost_ ? .6f : .25f);
    if (prevLoad - load_ > .02f && boost_ > .35f) lift_ = std::max(lift_, boost_);  // lift-off: bypass valve breath
    lift_ *= std::exp(-float(kBlock) / (kRate * .3f));
    surface_ = approach(surface_, std::clamp(s.surface, 0.f, 1.f), .08f);
    deck_ = approach(deck_, std::clamp(s.deck, 0.f, 1.f), .08f);
    overhead_ = approach(overhead_, std::clamp(s.overhead, 0.f, 1.f), .12f);
    if (overhead_ < .01f || s.overhead <= 0) ceiling_ = std::clamp(s.ceiling, 2.5f, 14.f);
    else ceiling_ = approach(ceiling_, std::clamp(s.ceiling, 2.5f, 14.f), .5f);
    // engine: crank cycle (two revolutions) phase step and harmonic weights
    cycleStepTarget_ = rpm_ / 120.f / kRate;
    float idle = 1.f - std::clamp((rpm_ - 750.f) / 500.f, 0.f, 1.f);
    float overrun = (1.f - effLoad) * std::clamp((rpm_ - 1100.f) / 900.f, 0.f, 1.f) * std::clamp(speed_ / 3.f, 0.f, 1.f);
    float level = .0098f * (1.f + 2.1f * rpmN) * (1.f + 1.5f * effLoad) * (1.f - .3f * overrun) * run_;
    float fc = 150.f + 230.f * effLoad + 120.f * rpmN;  // firewall and bulkhead transmission corner
    // V6 even fire: third engine order dominant, 1.5 order from bank imbalance, sixth order with load.
    static const int k[] = {1, 2, 3, 4, 6, 9, 12, 18};
    static const float w[] = {.05f, .16f, .34f, .07f, 1.f, .14f, .30f, .07f};
    for (int h = 0; h < 19; ++h) harmTarget_[h] = 0;
    for (int h = 0; h < 8; ++h) {
      float f = k[h] * rpm_ / 120.f, bright = (k[h] >= 9) ? (.35f + .9f * effLoad) * (1.f - .5f * overrun) : 1.f;
      float sub = f < 28.f ? (f / 28.f) * (f / 28.f) : 1.f;  // the cabin passes little below ~28 Hz
      harmTarget_[k[h]] = level * w[h] * bright * sub * lowPassGain(f, fc) * (1.f + .35f * idle * (k[h] == 3));
    }
    combust_.set(std::min(fc * 1.6f, 900.f), .7f);
    intake_.set(260.f + 340.f * rpmN, 1.1f);
    gCombust_.to(level * (.35f + .9f * effLoad));
    turbo_.set(2600.f + 1400.f * boost_, 2.2f);
    gTurbo_.to(.0045f * boost_ * boost_ * run_);
    whoosh_.set(1300.f, 1.4f);
    gWhoosh_.to(.006f * lift_ * run_);
    // road: rumble and tyre roar, both rising with speed, surface and deck
    float v = speed_;
    float roll = std::pow(std::min(v, 60.f) / 30.f, 1.35f);
    float pavers = std::clamp(surface_ / .55f, 0.f, 1.f) * (1.f - std::clamp((surface_ - .55f) / .45f, 0.f, 1.f));
    float loose = std::clamp((surface_ - .55f) / .45f, 0.f, 1.f);
    float under = 1.f + .25f * overhead_;  // enclosed span: tyre noise returns from above
    rumbleL_.set(95.f + 40.f * loose, .6f);  // band, so nothing below ~35 Hz pressures the ears
    rumbleR_.set(95.f + 40.f * loose, .6f);
    roarL_.set(380.f + 9.f * v + 120.f * surface_, .8f);
    roarR_.set(395.f + 9.f * v + 120.f * surface_, .8f);
    gRumble_.to(.15f * roll * (1.f + .6f * pavers + 1.1f * loose + .25f * deck_) * under);
    gRoar_.to(.085f * roll * (1.f + .35f * pavers + .5f * loose + .15f * deck_) * under);
    hollow_.set(82.f, 3.f);
    gHollow_.to(.06f * roll * deck_);
    patterRate_ = v / .21f / kRate;  // paving stone joints pass the tyres every ~21 cm
    gPatter_.to(.045f * std::min(v / 12.f, 1.5f) * pavers);
    // joints: front axle now, rear axle one wheelbase later
    if (s.joints != joints_) {
      if (s.joints > joints_ && v > .5f) {
        float amp = .045f * std::clamp(v / 20.f, .25f, 1.2f);
        queueThump(0, amp);
        queueThump(kWheelbase / v, amp * .85f);
      }
      joints_ = s.joints;
    }
    if (s.hits != hits_) {
      if (s.hits > hits_) {
        float amp = .16f * std::clamp(s.impact / 6.f, .15f, 1.f);
        queueThump(0, amp);
        crunchEnv_ = std::max(crunchEnv_, amp * .6f);
      }
      hits_ = s.hits;
    }
    // small random road imperfections, roughly one every 6 m, more on loose ground
    bumpTimer_ -= float(kBlock) / kRate;
    if (v > 1.f && bumpTimer_ <= 0) {
      float gap = (2.f + 8.f * (rng_.next() * .5f + .5f)) / (1.f + 3.f * loose + 1.f * pavers);
      bumpTimer_ = gap / v;
      queueThump(0, .010f * std::clamp(v / 15.f, .2f, 1.f) * (1.f + 2.f * loose) * (.4f + .6f * std::abs(rng_.next())));
    }
    thudBody_.set(58.f, 3.5f);
    thudClick_.set(1700.f, .9f);
    crunch_.set(900.f, .8f);
    // wind: A-pillar and mirror noise, rising faster than tyre roar; slow gusts
    float air = std::pow(std::min(v, 60.f) / 35.f, 2.3f);
    if (rng_.next() > .985f) gustTarget_ = rng_.next() * .5f + .5f;
    gust_ = approach(gust_, gustTarget_, 1.2f);
    windL_.set(600.f + 18.f * v, .6f);
    windR_.set(640.f + 18.f * v, .6f);
    hissL_.set(3200.f + 25.f * v, .7f);
    hissR_.set(3300.f + 25.f * v, .7f);
    gWind_.to(.085f * air * (.8f + .35f * gust_));
    gHiss_.to(.015f * air * (.7f + .5f * gust_));
    // traffic
    for (int i = 0; i < kVoices; ++i) voiceControl(voice_[i], s.traffic[i]);
    // reflection from a span overhead: one return per ear, delay = 2 x ceiling / c
    int tap = int(2.f * ceiling_ / kSoundSpeed * kRate);
    echoTapL_ = std::clamp(tap, 64, kEcho - 2);
    echoTapR_ = std::clamp(int(tap * 1.07f), 64, kEcho - 2);
    gEcho_.to(.45f * overhead_);
  }

  void queueThump(float delay, float amp) {
    for (int i = 0; i < 4; ++i)
      if (thumpAmp_[i] <= 0) {
        thumpQueue_[i] = delay * kRate;
        thumpAmp_[i] = amp;
        return;
      }
  }

  void voiceControl(VoiceState& vs, const Voice& in) {
    if (in.id != vs.now.id) {  // slot changes hands: fade the old car out before the new one takes the slot
      vs.next = in;
      vs.swapping = true;
    } else {
      vs.now = in;
      vs.swapping = false;
    }
    if (vs.swapping && std::abs(vs.gl.cur) + std::abs(vs.gr.cur) < .0004f) {
      vs.now = vs.next;
      vs.swapping = false;
    }
    const Voice& v = vs.now;
    float gain = vs.swapping || v.id == 0 ? 0.f : std::clamp(v.gain, 0.f, 1.f);
    float moving = std::clamp(v.speed / 14.f, 0.f, 1.5f);
    float behind = std::clamp(-v.front, 0.f, 1.f);
    float pan = std::clamp(v.pan, -1.f, 1.f), p = (pan + 1.f) * .25f * 3.14159265f;
    float level = gain * (.35f + .65f * moving) * (1.f - .3f * behind) * .07f;
    vs.gl.to(level * std::cos(p) * 1.41421356f);
    vs.gr.to(level * std::sin(p) * 1.41421356f);
    vs.hum.to(gain * .012f);
    float dop = std::clamp(v.doppler, .75f, 1.3f);
    vs.tyre.set((420.f + 10.f * v.speed) * dop, 1.1f);
    vs.humStep = (32.f + 2.2f * v.speed) * dop / kRate;
    // head shadow: the far ear hears a darker signal; glass passes more than the doors
    float near = 1400.f - 500.f * behind, far = 700.f - 250.f * behind;
    vs.cabinL.set(pan > 0 ? near + (far - near) * pan : near, .7f);
    vs.cabinR.set(pan < 0 ? near + (far - near) * -pan : near, .7f);
    int itd = int(std::abs(pan) * .00062f * kRate);  // up to .62 ms interaural delay
    vs.itdL = pan > 0 ? itd : 0;
    vs.itdR = pan < 0 ? itd : 0;
  }

  // ---- sample rate --------------------------------------------------------------------------------------------------
  void frame(float& outL, float& outR) {
    float L = 0, R = 0, exL = 0, exR = 0, echoInL = 0, echoInR = 0;
    float white = rng_.next(), wl = rngL_.next(), wr = rngR_.next(), wc = rngC_.next();
    if (buses & Engine) {
      cycleStep_ += (cycleStepTarget_ - cycleStep_) * .002f;
      cycle_ += cycleStep_;
      if (cycle_ >= 1.0) cycle_ -= 1.0;
      float th = kTau * float(cycle_), s1 = std::sin(th), c2 = 2.f * std::cos(th);
      float sPrev = 0, sCur = s1, e = 0;
      for (int h = 1; h <= 18; ++h) {
        harm_[h] += (harmTarget_[h] - harm_[h]) * .004f;
        e += harm_[h] * sCur;
        float sNext = c2 * sCur - sPrev;
        sPrev = sCur;
        sCur = sNext;
      }
      // firing pulses: six per cycle, each cylinder a little different
      float fire = float(cycle_) * 6.f, fpos = fire - std::floor(fire);
      if (fpos < lastFire_) fireAmp_ = 1.f + .14f * white;
      lastFire_ = fpos;
      float pulse = std::exp(-fpos * 9.f) * fireAmp_;
      float burst = combust_.low(white * pulse) * gCombust_.tick() * 6.f;
      float roar = intake_.band(wc) * gCombust_.cur * .5f * (.4f + pulse);
      float turbo = turbo_.band(white) * gTurbo_.tick() + whoosh_.band(wc) * gWhoosh_.tick();
      float eng = (e + burst + roar) * run_;
      L += eng * .96f + turbo * .9f;  // engine bay ahead and slightly right of the driver
      R += eng * 1.04f + turbo * 1.1f;
    }
    {
      float nl = .65f * wc + .35f * wl, nr = .65f * wc + .35f * wr;
      // paving stone patter: a jittered train of tyre impacts modulating mid-band noise
      patterPhase_ += patterRate_;
      if (patterPhase_ >= 1.f) {
        patterPhase_ -= 1.f;
        patterAmp_ = .6f + .4f * std::abs(white);
      }
      float pat = std::exp(-patterPhase_ * 6.f) * patterAmp_ - .28f;
      float rumL = rumbleL_.band(nl) * gRumble_.tick(), rumR = rumbleR_.band(nr) * gRumble_.cur;
      float rg = gRoar_.tick(), pg = gPatter_.tick();
      float roL = roarL_.band(nl) * (rg + pg * pat * 3.f), roR = roarR_.band(nr) * (rg + pg * pat * 3.f);
      float hol = hollow_.band(wc) * gHollow_.tick();
      if (buses & Road) {
        exL += rumL + roL + hol;
        exR += rumR + roR + hol;
      }
      echoInL += rumL + roL + hol;
      echoInR += rumR + roR + hol;
    }
    {
      float kick = 0;
      for (int i = 0; i < 4; ++i)
        if (thumpAmp_[i] > 0 && (thumpQueue_[i] -= 1.f) <= 0) {
          kick += thumpAmp_[i];
          clickEnv_ = std::max(clickEnv_, thumpAmp_[i]);
          thumpAmp_[i] = 0;
        }
      float body = thudBody_.band(kick * 40.f);
      clickEnv_ *= .9975f;
      crunchEnv_ *= .99985f;
      float click = thudClick_.band(white) * clickEnv_ * .25f + crunch_.low(wc) * crunchEnv_ * 1.6f;
      if (buses & Thump) {
        L += body + click;
        R += body + click;
      }
      echoInL += .3f * click;
      echoInR += .3f * click;
    }
    if (buses & Wind) {
      float gw = gWind_.tick(), gh = gHiss_.tick();
      float a = .3f * wc;
      L += windL_.band(a + .7f * wl) * gw + hissL_.band(wl) * gh;
      R += windR_.band(a + .7f * wr) * gw + hissR_.band(wr) * gh;
    }
    for (auto& vs : voice_) {
        float gl = vs.gl.tick(), gr = vs.gr.tick(), gh = vs.hum.tick();
        if (gl == 0 && gr == 0 && gh == 0 && vs.gl.step == 0 && vs.gr.step == 0) continue;
        vs.humPhase += vs.humStep;
        if (vs.humPhase >= 1.f) vs.humPhase -= 1.f;
        float hum = (std::sin(kTau * vs.humPhase) + .4f * std::sin(2 * kTau * vs.humPhase)) * gh;
        float src = vs.tyre.band(vs.rng.next()) + hum;
        vs.delay[vs.write] = src;
        float dl = vs.delay[(vs.write - vs.itdL) & 63], dr = vs.delay[(vs.write - vs.itdR) & 63];
        vs.write = (vs.write + 1) & 63;
        float tl = vs.cabinL.low(dl) * gl, tr = vs.cabinR.low(dr) * gr;
        if (buses & Traffic) {
          exL += tl;
          exR += tr;
        }
        echoInL += tl;
        echoInR += tr;
      }
    // reflections of the outside noise from a span above, a little darker than the direct sound
    float ge = gEcho_.tick();
    float rl = echoL_[(echoW_ - echoTapL_) & (kEcho - 1)], rr = echoR_[(echoW_ - echoTapR_) & (kEcho - 1)];
    echoLpL_ += .35f * (rl - echoLpL_);
    echoLpR_ += .35f * (rr - echoLpR_);
    echoL_[echoW_] = echoInL + .3f * echoLpR_;
    echoR_[echoW_] = echoInR + .3f * echoLpL_;
    echoW_ = (echoW_ + 1) & (kEcho - 1);
    if (buses & Echo) {
      L += echoLpL_ * ge;
      R += echoLpR_ * ge;
    }
    L += exL;
    R += exR;
    // DC block, master level, soft ceiling at -1 dBFS
    float g = master * start_;
    float yl = L - dcxL_ + .9974f * dcL_, yr = R - dcxR_ + .9974f * dcR_;
    dcxL_ = L;
    dcxR_ = R;
    dcL_ = yl;
    dcR_ = yr;
    outL = limit(yl * g);
    outR = limit(yr * g);
  }

  static float limit(float x) {
    constexpr float knee = .6f, ceil = .891f;
    float a = std::abs(x);
    if (a <= knee) return x;
    float y = knee + (ceil - knee) * std::tanh((a - knee) / (ceil - knee));
    return x < 0 ? -y : y;
  }
};
}  // namespace audio

// Latest State from the simulation thread, read by the audio callback. Each field is atomic; a callback may see a mix
// of two consecutive steps, which the generator's block smoothing hides.
struct SoundParameters {
  struct V {
    std::atomic<uint32_t> id{0};
    std::atomic<float> gain{0}, pan{0}, front{1}, doppler{1}, speed{0};
  };
  std::atomic<float> rpm{750}, pedal{0}, speed{0}, gear{1}, surface{0}, deck{0}, overhead{0}, ceiling{6}, joints{0},
      hits{0}, impact{0}, running{1};
  V traffic[audio::kVoices];
  void store(const audio::State& s) {
    constexpr auto o = std::memory_order_relaxed;
    rpm.store(s.rpm, o), pedal.store(s.load, o), speed.store(s.speed, o), gear.store(s.gear, o);
    surface.store(s.surface, o), deck.store(s.deck, o), overhead.store(s.overhead, o), ceiling.store(s.ceiling, o);
    joints.store(s.joints, o), hits.store(s.hits, o), impact.store(s.impact, o), running.store(s.running, o);
    for (int i = 0; i < audio::kVoices; ++i) {
      const audio::Voice& v = s.traffic[i];
      traffic[i].id.store(v.id, o), traffic[i].gain.store(v.gain, o), traffic[i].pan.store(v.pan, o);
      traffic[i].front.store(v.front, o), traffic[i].doppler.store(v.doppler, o), traffic[i].speed.store(v.speed, o);
    }
  }
  audio::State snapshot() const {
    constexpr auto o = std::memory_order_relaxed;
    audio::State s;
    s.rpm = rpm.load(o), s.load = pedal.load(o), s.speed = speed.load(o), s.gear = gear.load(o);
    s.surface = surface.load(o), s.deck = deck.load(o), s.overhead = overhead.load(o), s.ceiling = ceiling.load(o);
    s.joints = joints.load(o), s.hits = hits.load(o), s.impact = impact.load(o), s.running = running.load(o);
    for (int i = 0; i < audio::kVoices; ++i) {
      audio::Voice& v = s.traffic[i];
      v.id = traffic[i].id.load(o), v.gain = traffic[i].gain.load(o), v.pan = traffic[i].pan.load(o);
      v.front = traffic[i].front.load(o), v.doppler = traffic[i].doppler.load(o), v.speed = traffic[i].speed.load(o);
    }
    return s;
  }
};
using SoundGenerator = audio::Generator;

// Simulation side: mapped surfaces and bridge decks on a 40 m grid, plus voice slot bookkeeping.
class SoundScene {
  struct Seg {
    Vec3 a, b;
    float half, surface;
    bool drivable, deck;
  };
  std::vector<Seg> segs_;
  std::unordered_map<int64_t, std::vector<uint32_t>> grid_;
  static constexpr float kCell = 40.f;
  float jointsTravel_ = 0, joints_ = 0, lastOdo_ = 0;
  bool wasDeck_ = false, primed_ = false;
  uint32_t slots_[audio::kVoices]{};
  static int64_t key(int x, int z) { return (int64_t(x) << 32) ^ int64_t(uint32_t(z)); }

 public:
  static float surfaceOf(const Way& w, bool drivable) {
    std::string s = w.get("surface");
    if (s == "asphalt") return 0.f;
    if (s == "concrete" || s == "concrete:plates" || s == "concrete:lanes") return .2f;
    if (s == "paving_stones" || s == "sett" || s == "cobblestone" || s == "unhewn_cobblestone") return .55f;
    if (s == "paved") return drivable ? .1f : .55f;
    if (s == "gravel" || s == "sand" || s == "dirt" || s == "unpaved" || s == "grass" || s == "ground" ||
        s == "compacted" || s == "fine_gravel")
      return 1.f;
    return drivable ? 0.f : .55f;  // untagged footways in The Pearl are block paved
  }
  static bool drivableHighway(const std::string& h) {
    static const char* no[] = {"footway", "path", "cycleway", "steps", "pedestrian", "corridor", "bridleway", "bus_stop",
                               "crossing", "street_lamp", "speed_camera", "motorway_junction", "elevator", "platform"};
    for (const char* n : no)
      if (h == n) return false;
    return true;
  }

  void build(const MapData& map) {
    segs_.clear();
    grid_.clear();
    for (const Way& w : map.ways) {
      std::string h = w.get("highway");
      if (h.empty() || w.pts.size() < 2) continue;
      bool drive = drivableHighway(h);
      std::string wd = w.get("pearl:width");
      float width = wd.empty() ? (drive ? 6.5f : 3.f) : std::strtof(wd.c_str(), nullptr);
      std::string b = w.get("bridge");
      bool deck = !b.empty() && b != "no";
      float surf = surfaceOf(w, drive);
      for (size_t i = 1; i < w.pts.size(); ++i) {
        Vec3 a = w.pts[i - 1], c = w.pts[i];
        auto id = uint32_t(segs_.size());
        segs_.push_back({a, c, std::max(width, 2.f) * .5f, surf, drive, deck});
        int x0 = int(std::floor(std::min(a.x, c.x) / kCell)), x1 = int(std::floor(std::max(a.x, c.x) / kCell));
        int z0 = int(std::floor(std::min(a.z, c.z) / kCell)), z1 = int(std::floor(std::max(a.z, c.z) / kCell));
        for (int x = x0; x <= x1; ++x)
          for (int z = z0; z <= z1; ++z) grid_[key(x, z)].push_back(id);
      }
    }
  }
  size_t segments() const { return segs_.size(); }

  // Surface under p: nearest drivable segment within its half width, else a footway or plaza, else loose ground.
  // deck is set when that segment is a mapped bridge.
  float surfaceAt(Vec3 p, bool& deck) const {
    int cx = int(std::floor(p.x / kCell)), cz = int(std::floor(p.z / kCell));
    float bestD = 1e9f, bestW = 1e9f, sD = 1, sW = 1;
    bool deckD = false, deckW = false;
    for (int x = cx - 1; x <= cx + 1; ++x)
      for (int z = cz - 1; z <= cz + 1; ++z) {
        auto it = grid_.find(key(x, z));
        if (it == grid_.end()) continue;
        for (uint32_t id : it->second) {
          const Seg& s = segs_[id];
          float dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, l = dx * dx + dz * dz;
          float t = l > 0 ? std::clamp(((p.x - s.a.x) * dx + (p.z - s.a.z) * dz) / l, 0.f, 1.f) : 0.f;
          float ex = p.x - (s.a.x + dx * t), ez = p.z - (s.a.z + dz * t), d = std::sqrt(ex * ex + ez * ez);
          float over = d - s.half;
          if (over > .75f) continue;
          if (s.drivable && over < bestD) bestD = over, sD = s.surface, deckD = s.deck;
          if (!s.drivable && over < bestW) bestW = over, sW = s.surface, deckW = s.deck;
        }
      }
    if (bestD < 1e8f) return deck = deckD, sD;
    if (bestW < 1e8f) return deck = deckW, sW;
    deck = false;
    return 1.f;
  }

  audio::State update(const Motion& motion) {
    audio::State s;
    Pose p = motion.player();
    const auto& t = motion.telemetry();
    s.rpm = t.rpm;
    s.load = t.throttle;
    s.speed = p.speed;
    s.gear = float(t.gear);
    s.hits = float(t.hits);
    s.impact = t.impact;
    bool deck = false;
    s.surface = surfaceAt(p.p, deck);
    if (!motion.onRoad(p.p) && !deck && s.surface < .55f) s.surface = std::max(s.surface, .55f);  // kerb or verge
    // A deck carries the car well above the ground plane; a flat mapped bridge at grade sounds like the street.
    deck = deck && p.p.y > .8f;
    s.deck = deck ? 1.f : 0.f;
    // Expansion joints at both ends of a deck and every 30 m along it.
    if (!primed_) primed_ = true, wasDeck_ = deck, lastOdo_ = t.odometer;
    float moved = std::max(0.f, t.odometer - lastOdo_);
    if (t.odometer < lastOdo_) moved = 0;  // reset
    lastOdo_ = t.odometer;
    if (deck != wasDeck_) joints_ += 1, jointsTravel_ = 0;
    else if (deck && (jointsTravel_ += moved) >= 30.f) joints_ += 1, jointsTravel_ = 0;
    wasDeck_ = deck;
    s.joints = joints_;
    // A road span above: Motion's own deck heights, asked for the level nearest 7 m over the car.
    float above = motion.groundHeight(p.p, p.p.y + 7.f) - p.p.y;
    if (above > 3.f && above < 14.f) {
      s.overhead = std::clamp((14.f - above) / 6.f, .4f, 1.f);
      s.ceiling = above - .9f;  // deck structure depth
    }
    // Traffic: keep each car in its slot while it lives, fill free slots with the loudest newcomers.
    Vec3 fw = forward(p.yaw), rt = right(p.yaw), vme = fw * p.speed;
    audio::Voice cands[16];
    int nc = 0;
    for (const auto& car : motion.traffic()) {
      Vec3 d = car.pose.p - p.p;
      float dist = length(d);
      if (dist > 70.f || dist < .5f) continue;
      Vec3 u = d / dist;
      audio::Voice v;
      v.id = car.id + 1;
      float fade = std::clamp((70.f - dist) / 25.f, 0.f, 1.f);
      v.gain = std::min(1.f, 4.f / std::max(dist, 4.f)) * fade * fade;
      v.pan = std::clamp(dot(u, rt), -1.f, 1.f);
      v.front = std::clamp(dot(u, fw), -1.f, 1.f);
      Vec3 vcar = forward(car.pose.yaw) * car.pose.speed;
      float vr = dot(vcar - vme, u);  // positive when the gap opens
      v.doppler = std::clamp(audio::kSoundSpeed / (audio::kSoundSpeed + vr), .8f, 1.25f);
      v.speed = std::abs(car.pose.speed);
      if (nc < 16) cands[nc++] = v;
      else {
        int weakest = 0;
        for (int i = 1; i < 16; ++i) if (cands[i].gain < cands[weakest].gain) weakest = i;
        if (v.gain > cands[weakest].gain) cands[weakest] = v;
      }
    }
    bool used[16]{};
    for (int k = 0; k < audio::kVoices; ++k) {
      for (int i = 0; i < nc; ++i)
        if (slots_[k] && cands[i].id == slots_[k]) { s.traffic[k] = cands[i]; used[i] = true; }
      if (s.traffic[k].id != slots_[k]) slots_[k] = 0;
    }
    for (int k = 0; k < audio::kVoices; ++k) {
      if (slots_[k]) continue;
      int best = -1;
      for (int i = 0; i < nc; ++i)
        if (!used[i] && (best < 0 || cands[i].gain > cands[best].gain)) best = i;
      if (best >= 0) { s.traffic[k] = cands[best]; used[best] = true; slots_[k] = cands[best].id; }
    }
    // A much louder unslotted car takes over the quietest slot.
    for (int i = 0; i < nc; ++i) {
      if (used[i]) continue;
      int q = 0;
      for (int k = 1; k < audio::kVoices; ++k) if (s.traffic[k].gain < s.traffic[q].gain) q = k;
      if (cands[i].gain > 2.f * s.traffic[q].gain + .05f) { s.traffic[q] = cands[i]; slots_[q] = cands[i].id; used[i] = true; }
    }
    return s;
  }
  void reset() { primed_ = false; for (auto& x : slots_) x = 0; }
};
}  // namespace pearl
