// Keys, gamepad buttons and the blended live picture (src/AppCommands.hpp,
// src/AppBlend.hpp), without Cocoa.
#include "AppBlend.hpp"
#include "AppCommands.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
using namespace pearl;
using namespace pearl::appinput;
static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}

static void keys() {
  // US and British keyboards: position and letter agree.
  for (const auto &l : letters) {
    check(!driving(l.key), "no letter command on a driving key");
    check(letter(l.command) == l.letter - 'a' + 'A', "a menu shows the letter of the key");
    check(command(l.key, l.letter, false) == l.command && command(l.key, l.letter - 'a' + 'A', true) == l.command,
          "letter command with and without Shift");
    check(command(l.key, 0x0634, false) == l.command && command(l.key, 0, false) == l.command,
          "a layout without Latin letters uses the position");
    for (const auto &other : letters)
      check(&l == &other || (l.command != other.command && l.letter != other.letter && l.key != other.key),
            "commands, letters and positions differ");
  }
  for (unsigned k : {13u, 0u, 1u, 2u, 15u, 49u, 7u, 123u, 124u, 125u, 126u})
    check(command(k, 'e', false) == Command::None && command(k, 'e', true) == Command::None,
          "a driving key never starts a drive");
  // French: Z and Q lie under W and A, M beside L, W at the ANSI Z.
  check(command(13, 'z', false) == Command::None && command(0, 'q', false) == Command::None, "AZERTY pedals stay pedals");
  check(command(41, 'm', false) == Command::Sound, "AZERTY M is the sound");
  check(command(6, 'w', false) == Command::None && command(12, 'a', false) == Command::None,
        "AZERTY W and A are not commands");
  check(command(18, '&', false) == Command::Start1 && command(29, 0xE0, false) == Command::Start10,
        "the number row works by position");
  // A letter that lies elsewhere never also answers at its old place.
  check(command(35, 'l', false) == Command::Light && command(5, 'i', false) == Command::Isola, "Dvorak L and I");
  check(command(51, 0x7F, false) == Command::Recover && command(117, 0xF728, false) == Command::Recover &&
            command(51, 0x7F, true) == Command::Restart && command(117, 0xF728, true) == Command::Restart,
        "Delete recovers, Shift-Delete restarts");
  check(command(48, '\t', false) == Command::None && command(300, 0, false) == Command::None, "other keys do nothing");
  for (const auto &s : drivestarts::all)
    check(driveStart(command(s.key, 0, false)) == &s, "each measured drive keeps its key");
  check(!letter(Command::Recover) && !letter(Command::Start1), "no letter beside Delete and the numbers");
  check(!driveStart(Command::StRegis) && !driveStart(Command::StartBefore), "no measured drive beside the five");
  for (Command c : {Command::Tour, Command::Isola, Command::StRegis, Command::Venezia, Command::Safliya,
                    Command::StartBefore, Command::StartAfter, Command::Start1, Command::Start10})
    check(leaves(c), "drives and starts leave the place");
  for (Command c : {Command::None, Command::Camera, Command::HandsFree, Command::Sound, Command::Recover,
                    Command::Restart, Command::Previous})
    check(!leaves(c), "everything else stays or asks for it");
}

static void pad() {
  for (unsigned a = 0; a < Buttons; ++a)
    for (unsigned b = 0; b < a; ++b)
      check(command(Button(a)) != Command::None && command(Button(a)) != command(Button(b)),
            "each button has its own command");
  Presses p;
  const unsigned y = 1u << Y, menu = 1u << Menu;
  check(!p.update(y), "a button held at the start is not a press");
  check(!p.update(y) && !p.update(0), "nor its release");
  check(p.update(y) == y && !p.update(y), "one press acts once");
  check(p.update(y | menu) == menu, "a second button acts beside a held one");
  p.release();
  check(!p.update(y | menu), "held through a pause is not a press");
}

static void blend() {
  using namespace pearl::appblend;
  constexpr float pi = 3.14159265358979323846f;
  Pose a, b;
  a.p = {100, 2, -50};
  b.p = {100.2f, 2, -50.1f};
  a.yaw = pi - .01f;
  b.yaw = -pi + .01f;
  a.spin = 6.2f;
  b.spin = .1f;
  a.speed = 10;
  b.speed = 12;
  Pose half = between(a, b, .5f);
  check(std::fabs(half.p.x - 100.1f) < 1e-4f && std::fabs(half.p.z + 50.05f) < 1e-4f && half.speed == 11,
        "halfway between two steps");
  check(std::fabs(std::fabs(half.yaw) - pi) < 1e-5f, "yaw takes the short way round");
  check(std::fabs(std::remainder(half.spin - (6.2f + .5f * (.1f + 2 * pi - 6.2f)), 2 * pi)) < 1e-4f,
        "wheels keep turning forwards over the wrap");
  const Pose start = between(a, b, 0);
  check(std::memcmp(&start, &a, sizeof a) == 0, "part 0 is the older step");
  Pose far = b;
  far.p.x += 40;
  const Pose jumped = between(a, far, .5f);
  check(cut(a, far) && std::memcmp(&jumped, &far, sizeof far) == 0, "a new place is a cut");
  // Even motion on an uneven number of steps: 60 frames a second at 120 Hz with
  // the remainder close to a whole step.
  float shown = 0, step = .139f, least = 1e9f, most = 0;
  double left = .5 / 120 / 1000;
  int n = 0;
  for (int i = 0; i < 240; ++i) {
    left += 1. / 60 + (i % 3 - 1) * 1e-4;
    for (; left >= 1. / 120; left -= 1. / 120) ++n;
    Pose p, q;
    p.p.x = (n - 1) * step;
    q.p.x = n * step;
    const float x = between(p, q, float(left * 120)).p.x;
    if (i) {
      least = std::min(least, x - shown);
      most = std::max(most, x - shown);
    }
    shown = x;
  }
  std::fprintf(stderr, "distance per frame at 60 km/h: %.4f to %.4f m\n", least, most);
  check(least > .27f && most < .29f, "frames advance evenly");

  // Traffic: a removed car's place goes to the last one, and a new car appears.
  std::vector<TrafficCar> was(3), now(3), out;
  for (int i = 0; i < 3; ++i) {
    was[i].id = 11 + i;
    was[i].pose.p.x = 10.f * i;
  }
  now[0] = was[0];
  now[1] = was[2]; // 12 left, 13 moved up
  now[1].pose.p.x += .2f;
  now[1].braking = true;
  now[2].id = 14;
  now[2].pose.p.x = 77;
  between(was, now, .5f, out);
  check(out.size() == 3 && out[0].id == 11 && out[1].id == 13 && out[2].id == 14 && out[1].braking,
        "cars keep the order and state of the last step");
  check(out[0].pose.p.x == 0 && std::fabs(out[1].pose.p.x - 20.1f) < 1e-4f && out[2].pose.p.x == 77,
        "cars are paired by id");
  between({}, now, .5f, out);
  check(out.size() == 3 && out[2].pose.p.x == 77, "no earlier traffic");
}

int main() {
  keys();
  pad();
  blend();
  std::fprintf(stderr, "App input failures %d\n", failures);
  return failures ? 1 : 0;
}
