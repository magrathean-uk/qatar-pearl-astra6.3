#pragma once
// What the keys and the gamepad buttons ask for, apart from the pedals and the
// steering (docs/controls.md). A menu item can ask for the same commands.
// Portable, header only.
//   The pedals, the steering, R and X are matched by the position of the key, so
//   they lie under the same fingers on every keyboard.
//   Letters are matched by the character in the player's layout. A layout that
//   does not type Latin letters uses the positions of the US keyboard.
#include "DriveStarts.hpp"
#include <iterator>
namespace pearl::appinput {
enum class Command : unsigned char {
  None,
  Camera, HandsFree, Light, Night, Haze, BlueSky, Sound,
  Recover,  // the nearest lane, where the car is
  Restart,  // the last numbered start, or the start of the launch
  Previous, // where the player was before a drive or a start took the car away
  Tour, Isola, StRegis,
  Venezia, Gateway, Eastbound, Floresta, Safliya, // the order of drivestarts::all
  StartBefore, StartAfter,                           // the numbered start before or after this one
  Start1, Start10 = Start1 + 9,
};
struct Letter {
  Command command;
  char letter;        // as the documents and menus name it
  unsigned short key; // macOS virtual key code (ANSI layout)
};
inline constexpr Letter letters[]{
    {Command::Camera, 'c', 8},    {Command::HandsFree, 'p', 35}, {Command::Light, 'l', 37},
    {Command::Night, 'n', 45},    {Command::Haze, 'h', 4},       {Command::BlueSky, 'b', 11},
    {Command::Sound, 'm', 46},    {Command::Tour, 't', 17},      {Command::Isola, 'i', 34},
    {Command::StRegis, 'j', 38},
    {Command::Venezia, 'v', drivestarts::venezia.key},
    {Command::Gateway, 'g', drivestarts::gateway.key},
    {Command::Eastbound, 'e', drivestarts::eastbound.key},
    {Command::Floresta, 'f', drivestarts::floresta.key},
    {Command::Safliya, 'k', drivestarts::safliya.key},
};
// The letter that a menu shows beside a command, 0 for none.
inline char letter(Command c) {
  for (const auto &l : letters)
    if (l.command == c)
      return char(l.letter - 'a' + 'A');
  return 0;
}
inline constexpr unsigned short numbers[]{18, 19, 20, 21, 23, 22, 26, 28, 25, 29}; // 1 to 9, then 0
inline constexpr unsigned short kLookBack = 7;                                     // X, held

// W, A, S, D, R, Space, X and the arrows. No letter command may lie on them.
inline bool driving(unsigned key) {
  for (unsigned k : {13u, 0u, 1u, 2u, 15u, 49u, unsigned(kLookBack), 123u, 124u, 125u, 126u})
    if (key == k)
      return true;
  return false;
}
// typed: the character of the key without Command, Option or Control, 0 for none.
inline Command command(unsigned key, unsigned typed, bool shift) {
  if (driving(key))
    return Command::None;
  if (key == 51 || key == 117)
    return shift ? Command::Restart : Command::Recover;
  for (int i = 0; i < int(std::size(numbers)); ++i)
    if (key == numbers[i])
      return Command(int(Command::Start1) + i);
  if (typed >= 'A' && typed <= 'Z')
    typed += 'a' - 'A';
  const bool latin = typed >= 'a' && typed <= 'z';
  for (const auto &l : letters)
    if (latin ? typed == unsigned(l.letter) : key == l.key)
      return l.command;
  return Command::None;
}
// Moves the car to another part of the city. While the player drives, a key needs
// Shift for these and the gamepad ignores them.
inline bool leaves(Command c) { return c >= Command::Tour; }
// The measured drive behind a command, null for every other command.
inline const drivestarts::Start *driveStart(Command c) {
  const int i = int(c) - int(Command::Venezia);
  return i >= 0 && i < int(std::size(drivestarts::all)) ? &drivestarts::all[i] : nullptr;
}

// Gamepad buttons that act once per press. The sticks, the triggers, A, B and
// the click of the right stick are read as held inputs with the pedals.
enum Button : unsigned { Y, X, LeftShoulder, RightShoulder, Up, Down, Left, Menu, Buttons };
inline Command command(Button b) {
  switch (b) {
  case Y: return Command::Camera;
  case X: return Command::HandsFree;
  case LeftShoulder: return Command::StartBefore;
  case RightShoulder: return Command::StartAfter;
  case Up: return Command::Light;
  case Down: return Command::Night;
  case Left: return Command::Sound;
  case Menu: return Command::Recover;
  case Buttons: break;
  }
  return Command::None;
}
class Presses {
  unsigned down = 0;
  bool watching = false;

 public:
  // One bit per Button now held. Returns the bits that went down since the last
  // call. A button already held when the game takes over is not a press.
  unsigned update(unsigned now) {
    const unsigned fresh = watching ? now & ~down : 0;
    down = now;
    watching = true;
    return fresh;
  }
  void release() { watching = false; }
};
} // namespace pearl::appinput
