// One translation unit with the production Cocoa responders, Engine and capture
// helpers. No test code, input injection or extra switch in the shipped binary.
#define main pearlApplicationMain
#include "../src/App.mm"
#undef main
#include "ReverseInputScenario.hpp"

static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}

struct Key {
  unsigned short code;
  NSString *text;
};
static const Key wKey{13, @"w"}, aKey{0, @"a"}, sKey{1, @"s"}, dKey{2, @"d"},
    reverseKey{15, @"r"}, space{49, @" "}, camera{8, @"c"}, mute{46, @"m"},
    tourKey{17, @"t"}, causewayKey{34, @"i"}, demo{35, @"p"}, resetKey{51, @"\177"},
    behind{7, @"x"}, up{126, @"\uF700"}, down{125, @"\uF701"}, left{123, @"\uF702"}, rightKey{124, @"\uF703"};

static NSEvent *event(NSWindow *w, Key k, NSEventType type, bool repeat = false,
                      NSEventModifierFlags flags = 0) {
  return [NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:flags
                         timestamp:CACurrentMediaTime() windowNumber:w.windowNumber
                           context:nil characters:k.text charactersIgnoringModifiers:k.text
                         isARepeat:repeat keyCode:k.code];
}
static void press(NSWindow *w, Key k) { [w sendEvent:event(w, k, NSEventTypeKeyDown)]; }
static void release(NSWindow *w, Key k) { [w sendEvent:event(w, k, NSEventTypeKeyUp)]; }
static void tap(NSWindow *w, Key k) {
  press(w, k);
  release(w, k);
}
// Shift lets a drive or start key end a journey, and turns Delete into the restart.
static void shifted(NSWindow *w, Key k) {
  [w sendEvent:event(w, k, NSEventTypeKeyDown, false, NSEventModifierFlagShift)];
  release(w, k);
}
static void restart(NSWindow *w) { shifted(w, resetKey); }
static NSEvent *drag() {
  CGEventRef cg = CGEventCreateMouseEvent(nullptr, kCGEventLeftMouseDragged,
                                           CGPointMake(40, 40), kCGMouseButtonLeft);
  CGEventSetIntegerValueField(cg, kCGMouseEventDeltaX, 30);
  CGEventSetIntegerValueField(cg, kCGMouseEventDeltaY, 20);
  NSEvent *e = [NSEvent eventWithCGEvent:cg];
  CFRelease(cg);
  return e;
}
static NSEvent *button(NSWindow *w, NSEventType type) {
  return [NSEvent mouseEventWithType:type location:NSMakePoint(100, 100)
                       modifierFlags:0 timestamp:CACurrentMediaTime()
                        windowNumber:w.windowNumber context:nil eventNumber:1
                          clickCount:1 pressure:1];
}

// Exercise SoundOutput's actual mute/resume logic without any audio hardware.
@interface QuietEngine : NSObject
@property(nonatomic, getter=isRunning) BOOL running;
@end
@implementation QuietEngine
- (BOOL)startAndReturnError:(NSError **)error {
  self.running = YES;
  return YES;
}
- (void)stop { self.running = NO; }
@end

@interface MenuProbe : NSObject
@property(nonatomic) BOOL quit, map;
@end
@implementation MenuProbe
- (void)terminate:(id)sender { self.quit = YES; }
- (void)openDrivingGuide:(id)sender { self.map = YES; }
@end

// A journey survives stray keys, Delete frees the car where it is, P brings it to
// rest, X looks behind, and the live picture lies between two steps.
static void feelChecks(NSWindow *w, PearlView *v) {
  Engine &e = *v->engine;
  const Key eastKey{14, @"e"}, sunKey{37, @"l"}, one{18, @"1"}, eight{28, @"8"};
  auto run = [&](int ticks) { for (int i = 0; i < ticks; ++i) e.step(); };
  auto away = [](const auto &a, const auto &b) { return std::hypot(a.p.x - b.p.x, a.p.z - b.p.z); };
  auto sameView = [](const Camera &a, const Camera &b) {
    return length(a.p - b.p) < .005f && std::fabs(a.yaw - b.yaw) < .001f && std::fabs(a.pitch - b.pitch) < .001f;
  };

  e.prepare(Options{});
  restart(w);
  check(!e.returnToPrevious(), "no journey to return to after a launch");
  tap(w, eight);
  press(w, wKey);
  run(300);
  release(w, wKey);
  const Pose trip = e.motion.player();
  const int slot = e.sunSlot;
  check(e.underway() && away(trip, e.locations[7]) > kJourney, "a journey from start 8 under way");
  for (Key k : {eastKey, one, tourKey, causewayKey, eight}) {
    tap(w, k);
    check(!e.opt.demo && away(e.motion.player(), trip) == 0, "a stray drive or number key leaves a moving car alone");
  }
  tap(w, sunKey);
  check(e.sunSlot != slot, "the light still changes while driving");
  shifted(w, eastKey);
  check(e.opt.demo && e.driveStart == 3 && away(e.motion.player(), trip) > 500, "Shift-E ends the journey");
  run(240);
  tap(w, one); // guided: no Shift needed, and the scripted drive is not the journey to keep
  check(!e.driveStart && away(e.motion.player(), e.locations[0]) < .02f, "1 replaces the E drive");
  check(e.returnToPrevious() && away(e.motion.player(), trip) < .02f && !e.motion.player().speed &&
            !e.opt.demo && e.holdAtStart, "the previous position comes back, parked");

  // Delete: the nearest lane, facing the same way.
  press(w, wKey);
  run(240);
  press(w, dKey);
  run(60);
  release(w, dKey);
  release(w, wKey);
  const Pose stuck = e.motion.player();
  tap(w, resetKey);
  const Pose freed = e.motion.player();
  fprintf(stderr, "Delete moved the car %.2f m and turned it %.1f degrees\n", away(freed, stuck),
          std::remainder(freed.yaw - stuck.yaw, 2 * pearlPi) * 180 / pearlPi);
  check(away(freed, stuck) < 60 && !freed.speed && e.holdAtStart && e.motion.onRoad(freed.p) &&
            std::fabs(std::remainder(freed.yaw - stuck.yaw, 2 * pearlPi)) < pearlPi / 3,
        "Delete frees the car on a lane near by");
  run(600);
  check(away(e.motion.player(), freed) < .02f, "and holds it there");
  restart(w);
  check(away(e.motion.player(), e.locations[0]) < .02f, "Shift-Delete returns to the last numbered start");

  // P off: brakes to rest and holds.
  tap(w, demo);
  for (int i = 0; i < 2400 && e.motion.player().speed < 4; ++i) e.step();
  const float before = e.motion.player().speed;
  tap(w, demo);
  e.step();
  check(before >= 4 && !e.opt.demo && e.settling && e.controls.brake >= reverseinput::kSettle && !e.controls.throttle,
        "P off brakes");
  int ticks = 0;
  for (; ticks < 1800 && !e.holdAtStart; ++ticks) e.step();
  run(120);
  const Pose rest = e.motion.player();
  run(600);
  fprintf(stderr, "P off at %.2f m/s: held after %d ticks\n", before, ticks);
  check(!rest.speed && away(e.motion.player(), rest) < .01f && !e.settling, "P off stops the car and holds it");
  tap(w, demo);
  for (int i = 0; i < 2400 && e.motion.player().speed < 4; ++i) e.step();
  tap(w, demo);
  e.step();
  tap(w, left); // a short tap between two steps is an input
  e.step();
  check(!e.settling && !e.controls.brake, "steering takes over from the braking");

  // X: behind while it is held, in every view.
  restart(w);
  run(240);
  for (int view = 0; view < 3; ++view) {
    const Camera ahead = e.frame().camera;
    press(w, behind);
    run(240);
    const Camera back = e.frame().camera;
    check(std::cos(back.yaw - ahead.yaw) < -.9f, "X looks behind");
    check(view != 2 || dot(back.p - e.motion.player().p, forward(e.motion.player().yaw)) < -2.5f,
          "the bonnet view looks back from the tail");
    release(w, behind);
    run(240);
    check(!e.lookBack && sameView(e.frame().camera, ahead), "and ahead again on release");
    tap(w, camera);
  }
  check(!e.camera, "cockpit after the three views");

  // French layout: the letters follow the player's keys, the pedals their place.
  const bool muted = v->sound->muted;
  tap(w, {41, @"m"});
  check(v->sound->muted != muted, "AZERTY M is the sound key");
  tap(w, {41, @"m"});
  press(w, {13, @"z"});
  e.step();
  check(e.controls.throttle == 1, "AZERTY Z lies under the accelerator");
  release(w, {13, @"z"});
  check([PearlView labelForKey:13].length == 1, "the W position has a name in this layout");

  // The live picture. Physics and frame() keep the whole steps.
  e.prepare(Options{});
  restart(w);
  press(w, wKey);
  run(240);
  const Pose from = e.motion.player();
  const float then = e.time;
  e.stepLive(nil);
  const Pose to = e.motion.player();
  const Frame whole = e.frame(), old = e.liveFrame(0), half = e.liveFrame(.5f);
  const float stride = length(to.p - from.p);
  check(stride > .01f && std::fabs(length(half.camera.p - whole.camera.p) - .5f * stride) < .1f * stride &&
            std::fabs(length(old.camera.p - whole.camera.p) - stride) < .1f * stride,
        "the live camera lies between the last two steps");
  check(old.time >= then - 1e-4f && old.time < half.time && half.time < whole.time, "with its own time");
  const Camera again = e.frame().camera;
  check(std::memcmp(&whole.camera, &again, sizeof(Camera)) == 0 && e.time == whole.time, "drawing changes no state");
  release(w, wKey);
  tap(w, resetKey);
  const Camera placed = e.liveFrame(.5f).camera, exact = e.frame().camera;
  check(std::memcmp(&placed, &exact, sizeof(Camera)) == 0, "a placement is a cut");
  while (e.sunSlot) tap(w, sunKey);
  restart(w);
}

static void eachItem(NSMenu *menu, void (^visit)(NSMenuItem *)) {
  for (NSMenuItem *item in menu.itemArray) {
    visit(item);
    if (item.submenu)
      eachItem(item.submenu, visit);
  }
}
static NSMenuItem *itemFor(NSMenu *menu, SEL action, NSInteger tag = 0, NSString *name = nil) {
  __block NSMenuItem *found = nil;
  eachItem(menu, ^(NSMenuItem *item) {
    if (!found && item.action == action && item.tag == tag &&
        (!name || [item.representedObject isEqualToString:name]))
      found = item;
  });
  return found;
}
// Every pixel the view covers on its display. The view's own conversion follows its
// drawable size, so it cannot tell whether that size is the full one.
static NSSize displayPixels(NSView *v) {
  const CGFloat scale = v.window.backingScaleFactor;
  return NSMakeSize(v.bounds.size.width * scale, v.bounds.size.height * scale);
}
// The menu bar, the remembered settings, the size of the picture, the title and Save Picture.
static void menuChecks(NSWindow *w, AppDelegate *delegate, const std::string &out) {
  using appinput::Command;
  PearlView *v = delegate.view;
  Engine &e = *v->engine;
  NSMenu *menu = NSApp.mainMenu;
  auto choose = [&](NSMenuItem *item) {
    check(item && [delegate validateMenuItem:item], "the menu item is there and enabled");
    [NSApp sendAction:item.action to:item.target from:item];
    [delegate validateMenuItem:item];
  };
  auto command = [&](Command c) { return itemFor(menu, @selector(gameCommand:), NSInteger(c)); };
  auto setting = [&](NSString *name, int value) { return itemFor(menu, @selector(chooseSetting:), value, name); };

  // Bare keys belong to keyDown. The menu must never answer one first.
  for (const auto &l : appinput::letters)
    for (NSEventModifierFlags flags : {NSEventModifierFlags(0), NSEventModifierFlags(NSEventModifierFlagShift)})
      check(![menu performKeyEquivalent:event(w, {l.key, [NSString stringWithFormat:@"%c", l.letter]},
                                              NSEventTypeKeyDown, false, flags)],
            "a bare letter is no key equivalent");
  eachItem(menu, ^(NSMenuItem *item) {
    check(!item.keyEquivalent.length || (item.keyEquivalentModifierMask & NSEventModifierFlagCommand),
          "every key equivalent has Command");
    // AppKit gives an item that opens a submenu its own action and target, and sends it itself.
    check(item.hasSubmenu || !item.target || [item.target respondsToSelector:item.action],
          "every target answers its action");
  });
  for (int c = int(Command::Camera); c <= int(Command::Start10); ++c)
    if (Command(c) != Command::StartBefore && Command(c) != Command::StartAfter)
      check(command(Command(c)), "every command of the player is in a menu");
  for (const auto &f : appsettings::fields)
    if (f.allowed.size() > 2 || f.value == &appsettings::Settings::rate)
      for (int value : f.allowed)
        check(setting(@(f.name), value), "every offered value is in a menu");

  MenuProbe *probe = [MenuProbe new];
  itemFor(menu, @selector(openDrivingGuide:)).target = probe;
  itemFor(menu, @selector(terminate:)).target = probe;
  check([menu performKeyEquivalent:event(w, {44, @"/"}, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)] &&
            probe.map, "Command-/ opens the driving map");
  check([menu performKeyEquivalent:event(w, {12, @"q"}, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)] &&
            probe.quit && [delegate applicationShouldTerminateAfterLastWindowClosed:NSApp],
        "Command-Q action and last-window termination policy");
  for (NSURL *file in @[ delegate.drivingMap, delegate.credits ])
    check([NSFileManager.defaultManager isReadableFileAtPath:file.path], "map and credits are in the bundle");
  check(guideAlert().accessoryView.frame.size.height > 50, "the guide lists the keys");

  // Remembered settings, in a store of their own.
  NSString *suite = @"uk.magrathean.pearl.driverinput";
  NSUserDefaults *store = [[NSUserDefaults alloc] initWithSuiteName:suite];
  [store removePersistentDomainForName:suite];
  e.prepare(Options{});
  v->store = store;
  choose(setting(@"camera", 1));
  check(e.camera == 1 && setting(@"camera", 1).state == NSControlStateValueOn, "Chase is chosen and marked");
  choose(setting(@"light", 2));
  choose(command(Command::Haze));
  choose(command(Command::Sound));
  choose(setting(@"fieldOfView", 60));
  check(std::fabs(e.frame().camera.fov - pearlPi / 3) < 1e-4f, "the wider lens reaches the camera");
  choose(setting(@"frameRate", 30));
  check(v.preferredFramesPerSecond == 30, "30 Hz from the menu");
  const NSSize full = displayPixels(v);
  choose(setting(@"renderHeight", 1080));
  check(v.drawableSize.width <= 1920 && v.drawableSize.height <= 1080, "the lower resolution reaches the layer");
  choose(setting(@"renderHeight", 0));
  check(NSEqualSizes(v.drawableSize, full), "and full resolution takes every pixel");
  auto kept = storedSettings(store);
  check(kept.camera == 1 && kept.light == 2 && kept.haze && kept.muted && kept.angle == 60 && kept.rate == 30 &&
            !kept.height && ![store objectForKey:@"night"], "changed settings are stored, the others are not");
  tap(w, {45, @"n"}); // the game is paused: no key, no change
  check(![store objectForKey:@"night"], "a paused game stores nothing");
  [store setInteger:77 forKey:@"camera"];
  [store setObject:@"dusk" forKey:@"light"];
  kept = storedSettings(store);
  check(!kept.camera && !kept.light && kept.haze, "a stored value without a meaning falls back to the default");
  v->store = nil;
  choose(command(Command::Sound));
  choose(setting(@"renderHeight", 1440));
  check([store integerForKey:@"muted"] == 1, "without a store nothing is written");
  [store removePersistentDomainForName:suite];
  while (e.sunSlot) choose(command(Command::Light));
  e.prepare(Options{});
  [v updateCadence:NSProcessInfo.processInfo.thermalState];

  // Starts and the way back. The menu needs no Shift.
  check(delegate.starts.numberOfItems == (NSInteger)e.locations.size(),
        "the starts are listed");
  choose(command(Command::Start1));
  [v setGameActive:YES];
  check([w.title isEqualToString:@"Street 201, Qanat Quartier"], "street and district in the title");
  [v setGameActive:NO];
  check([w.title hasSuffix:@"(Paused)"], "and the pause");
  check(![delegate validateMenuItem:command(Command::Previous)], "no journey yet");
  e.keys[13] = true;
  for (int i = 0; i < 300; ++i) e.step();
  e.keys[13] = false;
  const Pose trip = e.motion.player();
  choose(command(Command::Venezia));
  check(e.driveStart == 1 && e.opt.demo, "a drive from the menu while the car moves");
  choose(command(Command::Previous));
  check(length(e.motion.player().p - trip.p) < .02f && !e.opt.demo, "and back to the journey");

  // Two pictures in one second are two files, and the clock stands still.
  NSURL *folder = [NSURL fileURLWithPath:@(out.c_str()) isDirectory:YES];
  const float then = e.time;
  NSURL *one = [v savePictureIn:folder], *two = [v savePictureIn:folder];
  NSBitmapImageRep *image = one ? [NSBitmapImageRep imageRepWithData:[NSData dataWithContentsOfURL:one]] : nil;
  check(one && two && ![one isEqual:two] && image.pixelsWide == 3840 && image.pixelsHigh == 2160 && e.time == then,
        "Save Picture writes new files of 3840 x 2160");
  check(![v savePictureIn:[folder URLByAppendingPathComponent:@"missing"]], "a missing folder is an error");
  e.prepare(Options{});
  e.restart();
}

static void inputChecks(NSWindow *w, AppDelegate *delegate, SoundOutput *output) {
  PearlView *v = delegate.view;
  Engine &e = *v->engine;
  check(!w.visible && w.firstResponder == v && v.paused, "hidden, paused, first responder");
  [v updateCadence:NSProcessInfoThermalStateNominal];
  check(v.preferredFramesPerSecond == 60, "normal cadence");
  [v updateCadence:NSProcessInfoThermalStateSerious];
  check(v.preferredFramesPerSecond == 30, "thermal cap");
  [v updateCadence:NSProcessInfo.processInfo.thermalState];
  [v setGameActive:YES];

  // A destination key should leave the driver a moment to look around.
  auto parkedAtStart = [&]() {
    Pose a = e.motion.player();
    float began = e.time;
    for (int i = 0; i < 1200; ++i) e.step();
    Pose b = e.motion.player();
    check(std::hypot(a.p.x-b.p.x, a.p.z-b.p.z) < .02f && !b.speed &&
          e.time-began > 9.9f, "parked until throttle while street life continues");
  };
  parkedAtStart();
  press(w, wKey);
  for (int i = 0; i < 120; ++i) e.step();
  check(e.motion.player().speed > .25f, "accelerator releases start hold");
  release(w, wKey);
  restart(w);
  parkedAtStart();
  tap(w, demo);
  check(e.opt.demo, "P starts drive");
  press(w, wKey);
  e.step();
  check(!e.opt.demo && e.controls.throttle == 1, "W takes over P drive");
  [delegate windowDidResignKey:[NSNotification notificationWithName:NSWindowDidResignKeyNotification object:w]];
  check(!e.keys[13] && v.paused && !output->audio.running, "focus loss pauses Metal, audio and W");
  [w sendEvent:event(w, wKey, NSEventTypeKeyDown, true)];
  press(w, aKey);
  [v mouseDragged:drag()];
  check(!e.keys[13] && !e.keys[0] && !e.lookYaw, "inactive events ignored");
  [v setGameActive:YES];
  [w sendEvent:event(w, wKey, NSEventTypeKeyDown, true)];
  check(!e.keys[13] && !v.paused && output->audio.running, "late repeat after refocus");
  press(w, wKey);
  [v flagsChanged:event(w, {55, @""}, NSEventTypeFlagsChanged, false, NSEventModifierFlagCommand)];
  check(!e.keys[13], "Command releases held keys");
  [w sendEvent:event(w, mute, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
  check(!output->muted, "Command-M does not mute");
  press(w, mute);
  [w sendEvent:event(w, mute, NSEventTypeKeyDown, true)];
  release(w, mute);
  check(output->muted && !output->audio.running, "M toggles once");
  [delegate windowWillMiniaturize:[NSNotification notificationWithName:NSWindowWillMiniaturizeNotification object:w]];
  check(v.paused && !v->last && !v->accumulated, "minimise suspends clock");
  [delegate refreshActivity];
  check(v.paused, "occluded window stays paused");
  [v setGameActive:YES];
  check(!output->audio.running, "mute survives refocus");
  tap(w, mute);
  check(!output->muted && output->audio.running, "M restores output");

  // H: marine haze, light only. Independent of the L sun cycle; Command-H is
  // not a game key; the drive, camera and sun slot carry on untouched.
  {
    const Key hazeKey{4, @"h"}, sunKey{37, @"l"};
    const bool before = e.haze;
    const int slot = e.sunSlot, view = e.camera;
    const Pose at = e.motion.player();
    [w sendEvent:event(w, hazeKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    check(e.haze == before && !e.keys[4], "Command-H is not a game key");
    press(w, hazeKey);
    [w sendEvent:event(w, hazeKey, NSEventTypeKeyDown, true)];
    release(w, hazeKey);
    check(e.haze != before && e.frame().haze == e.haze, "H toggles haze once");
    check(e.sunSlot == slot && e.camera == view && length(e.motion.player().p - at.p) < .0001f,
          "H keeps the sun, camera and drive");
    tap(w, sunKey);
    check(e.haze != before && e.sunSlot == (slot + 1) % film::sunPresets, "L keeps the haze");
    for (int i = 1; i < film::sunPresets; ++i) tap(w, sunKey);
    tap(w, hazeKey);
    check(e.haze == before && e.sunSlot == slot && !e.frame().haze, "H restores clear light");
  }

  // B: cloudless blue sky, light only, by the same rules as H: one toggle per
  // fresh press, Command-B is not a game key, the drive, camera and sun slot
  // carry on. It stays remembered through H, N, L and the Shift-Delete restart; the
  // shader hides it in haze, at night and for low L presets (docs/BlueSky.md).
  {
    const Key blueKey{11, @"b"}, hazeKey{4, @"h"}, nightKey{45, @"n"}, sunKey{37, @"l"};
    const bool before = e.blueSky, haze0 = e.haze, night0 = e.night;
    const int slot = e.sunSlot, view = e.camera;
    const Pose at = e.motion.player();
    auto kept = [&] { return e.blueSky != before && e.frame().blueSky == e.blueSky; };
    [w sendEvent:event(w, blueKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    check(e.blueSky == before && !e.keys[11] && e.frame().blueSky == before, "Command-B is not a game key");
    press(w, blueKey);
    [w sendEvent:event(w, blueKey, NSEventTypeKeyDown, true)];
    release(w, blueKey);
    check(kept(), "B toggles the blue sky once");
    check(e.haze == haze0 && e.night == night0 && e.sunSlot == slot && e.camera == view &&
              length(e.motion.player().p - at.p) < .0001f,
          "B keeps haze, night, sun, camera and drive");
    tap(w, hazeKey);
    check(kept() && e.haze != haze0 && e.frame().haze == e.haze, "H keeps B remembered");
    tap(w, hazeKey);
    tap(w, nightKey);
    check(kept() && e.night != night0 && e.frame().night == e.night, "N keeps B remembered");
    tap(w, nightKey);
    bool cycle = true;
    for (int i = 0; i < film::sunPresets; ++i) {
      tap(w, sunKey);
      cycle = cycle && kept();
    }
    check(cycle && e.sunSlot == slot, "every L preset keeps B remembered");
    restart(w);
    check(kept(), "Shift-Delete restart keeps B");
    tap(w, blueKey);
    check(e.blueSky == before && e.frame().blueSky == before && e.haze == haze0 && e.night == night0 &&
              e.sunSlot == slot,
          "second B restores the normal sky");
  }

  // J (St Regis drive) and N (night) through the same keyDown path as H and L.
  // J starts or restarts the hands-free route, any driving key takes over in
  // place, P, T, I and Shift-Delete replace it; N is light only and never touches
  // the drive. Neither changes haze, mute, camera or the L sun slot.
  {
    const Key regisKey{38, @"j"}, nightKey{45, @"n"}, sunKey{37, @"l"};
    const bool night0 = e.night, haze0 = e.haze, muted0 = output->muted;
    const int slot0 = e.sunSlot, view0 = e.camera;
    restart(w);
    const Pose parked = e.motion.player();
    auto same = [](const Pose &a, const Pose &b) {
      return length(a.p - b.p) < .0001f && a.yaw == b.yaw && a.speed == b.speed;
    };
    auto unchanged = [&](const char *label) {
      check(e.haze == haze0 && e.sunSlot == slot0 && e.camera == view0 &&
                output->muted == muted0 && e.frame().haze == haze0, label);
    };
    check(e.regisDrive.ready(), "St Regis route loaded");
    [w sendEvent:event(w, regisKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    check(!e.opt.arrival && !e.opt.demo && !e.keys[38] && same(e.motion.player(), parked),
          "Command-J is not a game key");
    press(w, regisKey);
    const Pose gate = e.motion.player();
    [w sendEvent:event(w, regisKey, NSEventTypeKeyDown, true)];
    release(w, regisKey);
    check(e.opt.arrival && e.opt.demo && !e.opt.tour && !e.opt.causeway && !e.director.active() &&
              e.regisLook.enabled && !gate.speed && !e.lookYaw &&
              std::hypot(gate.p.x + 1134.6f, gate.p.z + 93.1f) < 1.f && same(e.motion.player(), gate),
          "J starts the St Regis drive on Street 110, repeat ignored");
    unchanged("J keeps haze, sun slot, camera and mute");
    for (int i = 0; i < 600; ++i) e.step();
    const Pose rolling = e.motion.player();
    fprintf(stderr, "J after 5 s: x=%.3f z=%.3f speed=%.3f m/s moved=%.3f m\n", rolling.p.x,
            rolling.p.z, rolling.speed, length(rolling.p - gate.p));
    check(e.opt.arrival && e.opt.demo && e.regisLook.enabled && length(rolling.p - gate.p) > 1.f,
          "J drives hands-free");
    [w sendEvent:event(w, regisKey, NSEventTypeKeyDown, true)];
    check(e.opt.arrival && same(e.motion.player(), rolling), "held J repeat does not restart the drive");

    // N during the drive: light only, one toggle per fresh press.
    [w sendEvent:event(w, nightKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    check(e.night == night0 && !e.keys[45], "Command-N is not a game key");
    press(w, nightKey);
    [w sendEvent:event(w, nightKey, NSEventTypeKeyDown, true)];
    release(w, nightKey);
    check(e.night != night0 && e.frame().night == e.night, "N toggles night once");
    check(e.opt.arrival && e.opt.demo && e.regisLook.enabled && same(e.motion.player(), rolling),
          "N keeps the St Regis drive in place");
    unchanged("N keeps haze, sun slot, camera and mute");
    for (int i = 0; i < 120; ++i) e.step();
    check(e.opt.arrival && e.night != night0 && e.frame().night == e.night, "night persists while J drives");

    // A second J restarts at the same pose and keeps the night setting.
    tap(w, regisKey);
    check(e.opt.arrival && e.opt.demo && same(e.motion.player(), gate) && e.night != night0,
          "second J restarts the route and keeps night");

    // Transfer to manual: W takes over between ticks, in place, no reset.
    for (int i = 0; i < 600; ++i) e.step();
    const Pose handover = e.motion.player();
    press(w, wKey);
    check(!e.opt.arrival && !e.opt.demo && e.keys[13] && same(e.motion.player(), handover),
          "W takes over J between ticks without a reset");
    e.step();
    check(!e.opt.arrival && !e.opt.demo && !e.regisLook.enabled && e.controls.throttle == 1 &&
              length(e.motion.player().p - handover.p) < 1.f && e.night != night0,
          "manual throttle continues from the St Regis route");
    release(w, wKey);
    e.step();
    check(!tour::takeover(e.controls) && !e.opt.demo, "key-up after J leaves manual control");
    shifted(w, regisKey);
    check(e.opt.arrival && same(e.motion.player(), gate), "Shift-J after manual takeover restarts the route");
    for (int i = 0; i < 240; ++i) e.step();
    const Pose braking = e.motion.player();
    tap(w, sKey);
    check(!e.opt.arrival && !e.opt.demo && same(e.motion.player(), braking),
          "brief brake tap takes over J between ticks");

    // Autopilot selection: J and P, T, I replace each other; Shift-Delete parks.
    shifted(w, regisKey);
    for (int i = 0; i < 240; ++i) e.step();
    const Pose cruising = e.motion.player();
    tap(w, demo);
    check(!e.opt.demo && !e.opt.arrival && same(e.motion.player(), cruising), "P during J stops hands-free in place");
    tap(w, demo);
    check(e.opt.demo && !e.opt.arrival, "P selects the plain autopilot");
    tap(w, regisKey);
    check(e.opt.demo && e.opt.arrival && same(e.motion.player(), gate), "J replaces P");
    tap(w, tourKey);
    check(e.opt.tour && e.director.active() && !e.opt.arrival, "T replaces J");
    tap(w, regisKey);
    check(e.opt.arrival && !e.opt.tour && !e.director.active() && same(e.motion.player(), gate), "J replaces T");
    tap(w, causewayKey);
    check(e.opt.causeway && !e.opt.arrival, "I replaces J");
    tap(w, regisKey);
    check(e.opt.arrival && !e.opt.causeway && same(e.motion.player(), gate), "J replaces I");
    restart(w);
    check(!e.opt.arrival && !e.opt.demo && e.holdAtStart && length(e.motion.player().p - parked.p) < .02f,
          "Shift-Delete ends J at the default start");
    e.step();
    check(!e.regisLook.enabled && !e.regisLook.yaw && !e.regisLook.pitch, "St Regis glance cleared");

    // A second N restores the daylight setting; L after N selects daylight.
    tap(w, nightKey);
    check(e.night == night0 && e.sunSlot == slot0 && e.frame().night == night0, "second N restores daylight");
    tap(w, sunKey);
    tap(w, nightKey);
    tap(w, nightKey);
    check(e.night == night0 && e.sunSlot == (slot0 + 1) % film::sunPresets, "N keeps the selected L sun");
    tap(w, nightKey);
    tap(w, sunKey);
    check(!e.night && e.sunSlot == (slot0 + 2) % film::sunPresets, "L after N selects daylight");
    for (int i = 2; i < film::sunPresets; ++i) tap(w, sunKey);
    check(e.night == night0, "night restored");
    unchanged("J and N leave haze, sun slot, camera and mute as found");
    check(!e.opt.demo && !e.opt.arrival && !e.director.active() && length(e.motion.player().p - parked.p) < .02f,
          "J and N checks end parked at the default start");
  }

  // V and G (docs/DriveStarts.md): the measured starts of "--pose x z yaw
  // --demo" through the same keyDown path. A fresh press ends T, I, J, P and
  // look offsets, places the car, centres the view and arms the plain
  // autopilot; repeats and Command are ignored; light, camera and audio stay.
  // Manual keys take over in place, P, T, I, J and the number keys replace it,
  // Shift-Delete parks at the last numbered start. A --venezia or --gateway launch is
  // a plain --pose --demo run, so Shift-Delete there restarts at the measured point.
  {
    const Key veneziaKey{9, @"v"}, gatewayKey{5, @"g"}, regisKey{38, @"j"}, nightKey{45, @"n"},
        blueKey{11, @"b"}, hazeKey{4, @"h"};
    auto same = [](const Pose &a, const Pose &b) { return std::memcmp(&a, &b, sizeof(Pose)) == 0; };
    // Reference: what each command-line form places, from a fresh prepare.
    Options vPose, gPose, vFlag, gFlag;
    check(capture::parse({"--pose", "-638.58", "-730.6", "180", "--demo"}, vPose) &&
              capture::parse({"--pose", "-1264.1", "-179.92", "37", "--demo"}, gPose) &&
              capture::parse({"--venezia"}, vFlag) && capture::parse({"--gateway"}, gFlag),
          "parse --venezia, --gateway and their --pose --demo forms");
    e.prepare(vPose);
    const Pose vRef = e.motion.player();
    e.prepare(gPose);
    const Pose gRef = e.motion.player();
    for (const Options *o : {&vFlag, &gFlag}) {
      e.prepare(*o);
      const Pose ref = o == &vFlag ? vRef : gRef;
      check(same(e.motion.player(), ref) && e.opt.demo && e.opt.pose && !e.driveStart,
            "--venezia/--gateway launch places exactly the --pose --demo start");
      for (int i = 0; i < 240; ++i) e.step();
      restart(w);
      check(same(e.motion.player(), ref) && e.opt.demo && !e.driveStart,
            "Shift-Delete in a --venezia/--gateway launch restarts there, hands-free as --pose --demo");
    }
    e.prepare(Options{});
    restart(w);
    const Pose parked = e.motion.player();
    check(!e.opt.pose && !e.opt.demo && !e.driveStart && e.holdAtStart, "back to the default launch");
    const bool night0 = e.night, haze0 = e.haze, blue0 = e.blueSky, muted0 = output->muted;
    const int slot0 = e.sunSlot, view0 = e.camera;
    auto kept = [&](const char *label) {
      check(e.night == night0 && e.haze == haze0 && e.blueSky == blue0 && e.sunSlot == slot0 &&
                e.camera == view0 && output->muted == muted0 && e.frame().blueSky == blue0,
            label);
    };
    auto onStart = [&](const Pose &ref, int id, const char *label) {
      check(e.opt.demo && same(e.motion.player(), ref) && e.driveStart == id && !e.opt.tour &&
                !e.opt.causeway && !e.opt.arrival && !e.director.active() && !e.regisLook.enabled &&
                !e.lookYaw && !e.lookPitch && !e.orbitYaw && !e.stickYaw,
            label);
    };
    [w sendEvent:event(w, veneziaKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    [w sendEvent:event(w, gatewayKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    check(!e.opt.demo && !e.driveStart && !e.keys[9] && !e.keys[5] && same(e.motion.player(), parked),
          "Command-V and Command-G are not game keys");

    // V from a J drive with a look offset: J and the look end, V starts.
    tap(w, regisKey);
    for (int i = 0; i < 120; ++i) e.step();
    [v mouseDragged:drag()];
    check(e.opt.arrival && e.lookYaw, "J with a look offset before V");
    press(w, veneziaKey);
    [w sendEvent:event(w, veneziaKey, NSEventTypeKeyDown, true)];
    release(w, veneziaKey);
    onStart(vRef, 1, "V replaces J at exactly the --venezia pose, view centred, repeat ignored");
    kept("V keeps night, haze, blue sky, sun slot, camera and mute");
    int offRoad = 0;
    for (int i = 0; i < 20 * 120; ++i) {
      e.step();
      offRoad += !e.motion.telemetry().onRoad;
    }
    const Pose rolling = e.motion.player();
    fprintf(stderr, "V after 20 s: x=%.3f y=%.3f z=%.3f speed=%.3f m/s metres=%.1f hits=%d off_road_ticks=%d\n",
            rolling.p.x, rolling.p.y, rolling.p.z, rolling.speed, e.motion.telemetry().odometer,
            e.motion.telemetry().hits, offRoad);
    check(e.opt.demo && e.driveStart == 1 && length(rolling.p - vRef.p) > 60 && !offRoad &&
              !e.motion.telemetry().hits && !e.holdAtStart,
          "V drives hands-free over the canal with road walls and fixtures, no hits");
    [w sendEvent:event(w, veneziaKey, NSEventTypeKeyDown, true)];
    check(same(e.motion.player(), rolling) && e.driveStart == 1, "held V repeat does not restart");
    tap(w, veneziaKey);
    onStart(vRef, 1, "second V restarts at the same pose");

    // Light and camera keys during V: the drive carries on.
    for (int i = 0; i < 240; ++i) e.step();
    const Pose lit = e.motion.player();
    tap(w, nightKey);
    tap(w, blueKey);
    tap(w, hazeKey);
    tap(w, camera);
    check(e.opt.demo && e.driveStart == 1 && same(e.motion.player(), lit) && e.night != night0 &&
              e.blueSky != blue0 && e.haze != haze0 && e.camera == (view0 + 1) % 3,
          "N, B, H and C keep the V drive in place");
    tap(w, veneziaKey);
    check(e.camera == (view0 + 1) % 3 && e.night != night0 && e.blueSky != blue0 && e.haze != haze0,
          "V keeps the chosen camera and light");
    tap(w, nightKey);
    tap(w, blueKey);
    tap(w, hazeKey);
    tap(w, camera);
    tap(w, camera);
    kept("light and camera restored");

    // Manual takeover in place between ticks: W, then an arrow and a brake tap.
    for (int i = 0; i < 360; ++i) e.step();
    const Pose handover = e.motion.player();
    press(w, wKey);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), handover), "W takes over V without a reset");
    e.step();
    check(e.controls.throttle == 1 && length(e.motion.player().p - handover.p) < 1.f, "manual throttle continues");
    release(w, wKey);
    e.step();
    check(!tour::takeover(e.controls) && !e.opt.demo && !e.driveStart, "key-up after V leaves manual control");
    shifted(w, gatewayKey);
    onStart(gRef, 2, "Shift-G after manual driving starts at exactly the --gateway pose");
    for (int i = 0; i < 240; ++i) e.step();
    const Pose steering = e.motion.player();
    tap(w, left);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), steering), "left arrow takes over G in place");
    shifted(w, gatewayKey);
    for (int i = 0; i < 240; ++i) e.step();
    const Pose braking = e.motion.player();
    tap(w, sKey);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), braking), "brake tap takes over G in place");

    // P, T, I, J, number keys and the other start replace each other cleanly.
    shifted(w, gatewayKey);
    for (int i = 0; i < 240; ++i) e.step();
    const Pose cruising = e.motion.player();
    tap(w, demo);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), cruising), "P during G stops hands-free in place");
    tap(w, demo);
    check(e.opt.demo && !e.driveStart && !e.opt.tour, "P then selects the plain autopilot");
    tap(w, veneziaKey);
    onStart(vRef, 1, "V replaces P");
    tap(w, gatewayKey);
    onStart(gRef, 2, "G replaces V");
    tap(w, tourKey);
    check(e.opt.tour && e.director.active() && !e.driveStart, "T replaces G");
    tap(w, gatewayKey);
    onStart(gRef, 2, "G replaces T");
    tap(w, causewayKey);
    check(e.opt.causeway && e.opt.demo && !e.driveStart, "I replaces G");
    tap(w, veneziaKey);
    onStart(vRef, 1, "V replaces I");
    tap(w, regisKey);
    check(e.opt.arrival && e.opt.demo && !e.driveStart, "J replaces V");
    tap(w, gatewayKey);
    onStart(gRef, 2, "G replaces J");
    tap(w, {20, @"3"});
    check(!e.opt.demo && !e.driveStart && e.holdAtStart &&
              std::hypot(e.motion.player().p.x - e.locations[2].p.x, e.motion.player().p.z - e.locations[2].p.z) < .01f,
          "number key replaces G and parks");
    tap(w, gatewayKey);
    offRoad = 0;
    for (int i = 0; i < 20 * 120; ++i) {
      e.step();
      offRoad += !e.motion.telemetry().onRoad;
    }
    const Pose slip = e.motion.player();
    fprintf(stderr, "G after 20 s: x=%.3f z=%.3f speed=%.3f m/s metres=%.1f hits=%d off_road_ticks=%d\n", slip.p.x,
            slip.p.z, slip.speed, e.motion.telemetry().odometer, e.motion.telemetry().hits, offRoad);
    check(e.opt.demo && e.driveStart == 2 && slip.p.x - gRef.p.x > 40 && !offRoad && !e.motion.telemetry().hits,
          "G drives hands-free east along the slip with road walls and fixtures, no hits");
    restart(w);
    check(!e.opt.demo && !e.driveStart && !e.opt.pose && e.holdAtStart &&
              length(e.motion.player().p - e.locations[2].p) < .02f,
          "Shift-Delete ends G at the last numbered start");
    parkedAtStart();
    kept("V and G leave light, camera and mute as found");
  }

  // E (docs/DriveStarts.md): the measured eastbound start, key code 14, through
  // the same keyDown path as V and G. Exactly --eastbound and "--pose 39.25
  // -163.41 108 --demo"; a fresh press places the car at once; repeat and
  // Command-E are ignored. 20 s hands-free from E with the normal traffic and
  // road walls, then S takes over in place, brakes to a standstill and backs up.
  // Traffic timing is not asserted: only the player's own pose, hits and road.
  {
    const Key eastKey{14, @"e"}, veneziaKey{9, @"v"}, gatewayKey{5, @"g"};
    auto same = [](const Pose &a, const Pose &b) { return std::memcmp(&a, &b, sizeof(Pose)) == 0; };
    Options ePose, eFlag;
    check(capture::parse({"--pose", "39.25", "-163.41", "108", "--demo"}, ePose) && capture::parse({"--eastbound"}, eFlag),
          "parse --eastbound and its --pose --demo form");
    e.prepare(ePose);
    const Pose eRef = e.motion.player();
    e.prepare(eFlag);
    check(same(e.motion.player(), eRef) && e.opt.demo && e.opt.pose && !e.driveStart,
          "--eastbound launch places exactly the --pose 39.25 -163.41 108 --demo start");
    for (int i = 0; i < 240; ++i) e.step();
    restart(w);
    check(same(e.motion.player(), eRef) && e.opt.demo && !e.driveStart,
          "Shift-Delete in an --eastbound launch restarts there, hands-free as --pose --demo");
    e.prepare(Options{});
    restart(w);
    const Pose parked = e.motion.player();
    check(!e.opt.pose && !e.opt.demo && !e.driveStart && e.holdAtStart, "back to the default launch before E");
    const bool night0 = e.night, haze0 = e.haze, blue0 = e.blueSky, muted0 = output->muted;
    const int slot0 = e.sunSlot, view0 = e.camera;
    auto onStart = [&](const Pose &ref, int id, const char *label) {
      check(e.opt.demo && same(e.motion.player(), ref) && e.driveStart == id && !e.opt.tour && !e.opt.causeway &&
                !e.opt.arrival && !e.director.active() && !e.regisLook.enabled && !e.lookYaw && !e.lookPitch &&
                !e.orbitYaw && !e.stickYaw,
            label);
    };

    // Command-E and a stray autorepeat never start it.
    [w sendEvent:event(w, eastKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    [w sendEvent:event(w, eastKey, NSEventTypeKeyDown, true)];
    check(!e.opt.demo && !e.driveStart && !e.keys[14] && same(e.motion.player(), parked),
          "Command-E and E autorepeat are not game keys");

    // A fresh E with a look offset: placed at once, view centred, repeat ignored.
    [v mouseDragged:drag()];
    check(e.lookYaw, "look offset before E");
    press(w, eastKey);
    onStart(eRef, 3, "E places exactly the --eastbound pose before any tick, view centred");
    [w sendEvent:event(w, eastKey, NSEventTypeKeyDown, true)];
    release(w, eastKey);
    onStart(eRef, 3, "held E repeat is ignored");
    check(e.night == night0 && e.haze == haze0 && e.blueSky == blue0 && e.sunSlot == slot0 && e.camera == view0 &&
              output->muted == muted0,
          "E keeps night, haze, blue sky, sun slot, camera and mute");

    // 20 s hands-free from E.
    int offRoad = 0;
    for (int i = 0; i < 20 * 120; ++i) {
      e.step();
      offRoad += !e.motion.telemetry().onRoad;
    }
    const Pose east = e.motion.player();
    const int eastHits = e.motion.telemetry().hits;
    fprintf(stderr, "E after 20 s: x=%.3f z=%.3f speed=%.3f m/s metres=%.1f hits=%d off_road_ticks=%d\n", east.p.x,
            east.p.z, east.speed, e.motion.telemetry().odometer, eastHits, offRoad);
    check(e.opt.demo && e.driveStart == 3 && length(east.p - eRef.p) > 60 && east.p.x - eRef.p.x > 40 && !offRoad &&
              !eastHits && !e.holdAtStart,
          "E drives hands-free east from the coral corner with road walls and fixtures, no hits or off-road");
    [w sendEvent:event(w, eastKey, NSEventTypeKeyDown, true)];
    check(same(e.motion.player(), east) && e.driveStart == 3, "held E repeat does not restart the drive");

    // S takes over the E drive in place. Moving (the usual case), it brakes to a
    // standstill, pauses, then backs up; if the autopilot happens to be waiting
    // at a give-way at 20 s, S at rest backs up at once (src/ReverseInput.hpp).
    const bool moving = std::fabs(east.speed) >= reverseinput::kStill;
    press(w, sKey);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), east), "S takes over E in place, no teleport");
    e.step();
    check(length(e.motion.player().p - east.p) < 1.f &&
              (moving ? e.controls.brake == 1 && !e.controls.throttle && !e.controls.reverse
                      : e.controls.reverse && e.controls.throttle == 1 && !e.controls.brake),
          "S brakes the moving E car it took over (or backs up at once from rest)");
    int n = 0;
    while (moving && n < 900 && e.motion.player().speed != 0) {
      e.step();
      ++n;
    }
    const Pose stopped = moving ? e.motion.player() : east;
    check(!moving || (stopped.speed == 0 && !e.controls.reverse), "held S brakes the E car to a standstill");
    n = 0;
    while (n < 600 && !(e.motion.player().speed < -.5f)) {
      e.step();
      ++n;
    }
    const Pose backing = e.motion.player();
    float roll = 0; // wheel roll over 30 ticks of backing: negative when the wheels turn backwards
    for (int i = 0; i < 30; ++i) {
      const float s0 = e.motion.player().spin;
      e.step();
      roll += std::remainder(e.motion.player().spin - s0, 2 * pearlPi);
    }
    const Pose back = e.motion.player();
    const float along = dot(back.p - stopped.p, forward(stopped.yaw));
    fprintf(stderr, "E then S (%s): stopped at %.3f,%.3f, backing after %d ticks, speed=%.3f m/s along=%.3f m roll=%.3f rad gear=%d hits=%d\n",
            moving ? "braked" : "from rest", stopped.p.x, stopped.p.z, n, back.speed, along, roll, e.motion.telemetry().gear,
            e.motion.telemetry().hits - eastHits);
    check(backing.speed < -.5f && back.speed < -.5f && along < -.1f && roll < 0 && e.motion.telemetry().gear == -1 &&
              e.controls.reverse,
          "held S after the E stop backs up: negative speed, backwards travel and wheel roll");
    release(w, sKey);
    e.step();
    check(e.holdAtStart && !tour::takeover(e.controls) && !e.opt.demo, "releasing S after E parks under manual control");

    // E among the other starts, then Shift-Delete parks at the launch start.
    shifted(w, veneziaKey); // still rolling back
    tap(w, eastKey);
    onStart(eRef, 3, "E replaces V");
    tap(w, gatewayKey);
    check(e.driveStart == 2 && e.opt.demo, "G replaces E");
    tap(w, eastKey);
    onStart(eRef, 3, "E replaces G");
    tap(w, demo);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), eRef), "P during E stops hands-free in place");
    tap(w, eastKey);
    onStart(eRef, 3, "E after P");
    restart(w);
    check(!e.opt.demo && !e.driveStart && !e.opt.pose && e.holdAtStart && length(e.motion.player().p - parked.p) < .02f,
          "Shift-Delete ends E at the default start");
    parkedAtStart();
    check(e.night == night0 && e.haze == haze0 && e.blueSky == blue0 && e.sunSlot == slot0 && e.camera == view0 &&
              output->muted == muted0,
          "E leaves light, camera and mute as found");
  }

  // F (docs/DriveStarts.md): key code 3, exactly "--pose 795.37 -200.93 100.2 --demo";
  // moving within 2 s with no input, 20 s east along the long park with the normal
  // traffic, road walls and fixtures, then S brakes and backs up.
  {
    const Key fKey{3, @"f"}, eastKey{14, @"e"};
    auto same = [](const Pose &a, const Pose &b) { return std::memcmp(&a, &b, sizeof(Pose)) == 0; };
    Options fPose, fFlag;
    check(capture::parse({"--pose", "795.37", "-200.93", "100.2", "--demo"}, fPose) && capture::parse({"--floresta"}, fFlag),
          "parse --floresta and its --pose --demo form");
    e.prepare(fPose);
    const Pose fRef = e.motion.player();
    e.prepare(fFlag);
    check(same(e.motion.player(), fRef) && e.opt.demo && e.opt.pose && !e.driveStart,
          "--floresta launch places exactly the --pose 795.37 -200.93 100.2 --demo start");
    for (int i = 0; i < 240; ++i) e.step();
    restart(w);
    check(same(e.motion.player(), fRef) && e.opt.demo && !e.driveStart, "Shift-Delete in a --floresta launch restarts there");
    e.prepare(Options{});
    restart(w);
    const Pose parked = e.motion.player();
    const bool night0 = e.night, haze0 = e.haze, blue0 = e.blueSky, muted0 = output->muted;
    const int slot0 = e.sunSlot, view0 = e.camera;
    auto onStart = [&](const char *label) {
      check(e.opt.demo && same(e.motion.player(), fRef) && e.driveStart == 4 && !e.opt.tour && !e.opt.causeway &&
                !e.opt.arrival && !e.director.active() && !e.lookYaw && !e.lookPitch && !e.orbitYaw && !e.stickYaw,
            label);
    };
    [w sendEvent:event(w, fKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    [w sendEvent:event(w, fKey, NSEventTypeKeyDown, true)];
    check(!e.opt.demo && !e.driveStart && !e.keys[3] && same(e.motion.player(), parked),
          "Command-F and F autorepeat are not game keys");
    [v mouseDragged:drag()];
    press(w, fKey);
    onStart("F places exactly the --floresta pose before any tick, view centred");
    [w sendEvent:event(w, fKey, NSEventTypeKeyDown, true)];
    release(w, fKey);
    onStart("held F repeat is ignored");
    int offRoad = 0;
    float early = 0;
    for (int i = 0; i < 20 * 120; ++i) {
      e.step();
      offRoad += !e.motion.telemetry().onRoad;
      if (i == 239) early = e.motion.player().speed;
    }
    const Pose park = e.motion.player();
    const int fHits = e.motion.telemetry().hits;
    fprintf(stderr, "F after 20 s: x=%.3f z=%.3f speed=%.3f m/s at 2 s %.3f hits=%d off_road_ticks=%d\n", park.p.x,
            park.p.z, park.speed, early, fHits, offRoad);
    check(e.opt.demo && e.driveStart == 4 && early > 2 && park.p.x - fRef.p.x > 150 && !offRoad && !fHits,
          "F drives hands-free east along the long park with road walls and fixtures, no hits or off-road");
    const bool moving = std::fabs(park.speed) >= reverseinput::kStill;
    press(w, sKey);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), park), "S takes over F in place, no teleport");
    e.step();
    check(moving ? e.controls.brake == 1 && !e.controls.throttle && !e.controls.reverse
                 : e.controls.reverse && e.controls.throttle == 1,
          "S brakes the moving F car (or backs up at once from rest)");
    for (int n = 0; n < 1500 && !(e.motion.player().speed < -.5f); ++n) e.step();
    check(e.motion.player().speed < -.5f && e.motion.telemetry().gear == -1 && e.motion.telemetry().hits == fHits,
          "held S after the F stop backs up without a hit");
    release(w, sKey);
    e.step();
    check(e.holdAtStart && !e.opt.demo, "releasing S after F parks under manual control");
    shifted(w, eastKey); // still rolling back
    check(e.driveStart == 3 && e.opt.demo, "E replaces F");
    tap(w, fKey);
    onStart("F replaces E");
    tap(w, demo);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), fRef), "P during F stops hands-free in place");
    restart(w);
    check(!e.opt.demo && !e.driveStart && !e.opt.pose && e.holdAtStart && length(e.motion.player().p - parked.p) < .02f,
          "Shift-Delete ends F at the default start");
    parkedAtStart();
    check(e.night == night0 && e.haze == haze0 && e.blueSky == blue0 && e.sunSlot == slot0 && e.camera == view0 &&
              output->muted == muted0,
          "F leaves light, camera and mute as found");
  }

  // K (docs/DriveStarts.md): key code 40, exactly "--pose -2253.0791 -348.2090 99.549 --demo" at
  // the Al Safliya entrance; moving within 2 s with no input, 20 s on with the normal traffic,
  // road walls and fixtures, then Down brakes and backs up.
  {
    const Key kKey{40, @"k"}, fKey{3, @"f"};
    auto same = [](const Pose &a, const Pose &b) { return std::memcmp(&a, &b, sizeof(Pose)) == 0; };
    Options kPose, kFlag;
    check(capture::parse({"--pose", "-2253.0791", "-348.2090", "99.549", "--demo"}, kPose) && capture::parse({"--safliya"}, kFlag),
          "parse --safliya and its --pose --demo form");
    e.prepare(kPose);
    const Pose kRef = e.motion.player();
    e.prepare(kFlag);
    check(same(e.motion.player(), kRef) && e.opt.demo && e.opt.pose && !e.driveStart, "--safliya launch places exactly the --pose --demo start");
    for (int i = 0; i < 240; ++i) e.step();
    restart(w);
    check(same(e.motion.player(), kRef) && e.opt.demo && !e.driveStart, "Shift-Delete in a --safliya launch restarts there");
    e.prepare(Options{});
    restart(w);
    const Pose parked = e.motion.player();
    auto onStart = [&](const char *label) {
      check(e.opt.demo && same(e.motion.player(), kRef) && e.driveStart == 5 && !e.opt.tour && !e.opt.causeway &&
                !e.opt.arrival && !e.director.active() && !e.lookYaw && !e.lookPitch && !e.orbitYaw && !e.stickYaw,
            label);
    };
    [w sendEvent:event(w, kKey, NSEventTypeKeyDown, false, NSEventModifierFlagCommand)];
    [w sendEvent:event(w, kKey, NSEventTypeKeyDown, true)];
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), parked), "Command-K and K autorepeat are not game keys");
    [v mouseDragged:drag()];
    press(w, kKey);
    onStart("K places exactly the --safliya pose before any tick, view centred");
    [w sendEvent:event(w, kKey, NSEventTypeKeyDown, true)];
    release(w, kKey);
    onStart("held K repeat is ignored");
    int offRoad = 0;
    float early = 0;
    for (int i = 0; i < 20 * 120; ++i) {
      e.step();
      offRoad += !e.motion.telemetry().onRoad;
      if (i == 239) early = e.motion.player().speed;
    }
    const Pose park = e.motion.player();
    const int kHits = e.motion.telemetry().hits;
    fprintf(stderr, "K after 20 s: x=%.3f z=%.3f speed=%.3f m/s at 2 s %.3f hits=%d off_road_ticks=%d\n", park.p.x,
            park.p.z, park.speed, early, kHits, offRoad);
    check(e.opt.demo && e.driveStart == 5 && early > 2 && park.p.x - kRef.p.x > 60 && !offRoad && !kHits,
          "K drives hands-free from the Al Safliya entrance with road walls and fixtures, no hits or off-road");
    const bool moving = std::fabs(park.speed) >= reverseinput::kStill;
    press(w, down);
    check(!e.opt.demo && !e.driveStart && same(e.motion.player(), park), "Down takes over K in place, no teleport");
    e.step();
    check(moving ? e.controls.brake == 1 && !e.controls.throttle && !e.controls.reverse
                 : e.controls.reverse && e.controls.throttle == 1,
          "Down brakes the moving K car (or backs up at once from rest)");
    for (int n = 0; n < 1500 && !(e.motion.player().speed < -.5f); ++n) e.step();
    check(e.motion.player().speed < -.5f && e.motion.telemetry().gear == -1 && e.motion.telemetry().hits == kHits,
          "held Down after the K stop backs up without a hit");
    release(w, down);
    shifted(w, fKey); // still rolling back
    check(e.driveStart == 4 && e.opt.demo, "F replaces K");
    tap(w, kKey);
    onStart("K replaces F");
    restart(w);
    check(!e.opt.demo && !e.driveStart && !e.opt.pose && e.holdAtStart && length(e.motion.player().p - parked.p) < .02f,
          "Shift-Delete ends K at the default start");
    parkedAtStart();
  }

  press(w, aKey);
  [w makeFirstResponder:nil];
  check(!e.keys[0], "resigning keyboard focus releases steering");
  NSEvent *click = button(w, NSEventTypeLeftMouseDown);
  [v mouseDown:click];
  check([v acceptsFirstMouse:click] && w.firstResponder == v, "pointer restores keyboard focus");
  [v mouseDragged:drag()];
  check(e.lookYaw > 0 && e.lookPitch < 0, "look in cockpit");
  tap(w, camera);
  [v mouseDragged:drag()];
  check(e.camera == 1 && e.orbitYaw > 0 && e.orbitPitch > 0 && !e.lookYaw, "chase orbit");
  [v rightMouseDown:button(w, NSEventTypeRightMouseDown)];
  check(!e.orbitYaw && !e.orbitPitch, "right click centres");
  tap(w, camera);
  check(e.camera == 2, "bonnet");
  tap(w, camera);
  check(!e.camera, "back in cockpit");

  const unsigned short numbers[] = {18, 19, 20, 21, 23, 22, 26, 28, 25, 29};
  check(e.locations.size() == std::size(numbers), "ten starts loaded");
  for (int i = 0; i < int(std::size(numbers)) && i < (int)e.locations.size(); ++i) {
    if (i == 1) tap(w, tourKey);
    [v mouseDragged:drag()];
    tap(w, {numbers[i], [NSString stringWithFormat:@"%d", (i + 1) % 10]});
    Pose p = e.motion.player();
    const Spawn &start = e.locations[i];
    check(std::hypot(p.p.x - start.p.x, p.p.z - start.p.z) < .01f &&
              std::abs(std::remainder(p.yaw - start.yaw, 2 * pearlPi)) < .001f &&
              !p.speed && !e.lookYaw && !e.opt.demo && !e.director.active(),
          "number key jumps to correct start, centred and out of tour");
    parkedAtStart();
  }
  restart(w);
  check(length(e.motion.player().p - e.locations[9].p) < .02f, "Shift-Delete returns to the last numbered start");
  tap(w, {18, @"1"});
  restart(w);
  check(std::abs(e.motion.player().p.x - tour::startX) < .02f, "Shift-Delete restores start");
  tap(w, demo);
  tap(w, demo);
  check(!e.opt.demo, "P toggles off");
  tap(w, causewayKey);
  Pose west = e.motion.player();
  check(e.opt.causeway && e.opt.demo && !e.opt.tour && west.p.x > 2200 && west.p.x < 2230,
        "I chooses the causeway approach");
  for (int i = 0; i < 12 * 120; ++i) e.step();
  check(e.motion.player().p.x > 2240 && e.motion.player().p.y > .5f && !e.holdAtStart &&
        !e.motion.telemetry().hits, "I releases the brake and drives onto the deck");
  tap(w, causewayKey);
  check(length(e.motion.player().p - west.p) < .01f, "I restarts the crossing");
  tap(w, reverseKey);
  check(!e.opt.demo && !e.opt.causeway, "reverse tap takes over from the causeway");
  tap(w, causewayKey);
  tap(w, tourKey);
  check(!e.opt.causeway && e.opt.tour && e.director.active(), "T replaces I");
  tap(w, causewayKey);
  check(e.opt.causeway && !e.opt.tour && !e.director.active(), "I replaces T");
  restart(w);
  check(!e.opt.causeway && !e.opt.demo && e.holdAtStart, "Shift-Delete parks after I");
  tap(w, tourKey);
  [v mouseDragged:drag()];
  e.step();
  check(e.director.active() && e.opt.demo && e.opt.tour, "looking keeps tour running");
  restart(w);
  check(!e.director.active() && !e.opt.demo && !e.lookYaw, "reset ends tour");
  tap(w, tourKey);
  tap(w, reverseKey);
  check(!e.opt.demo && !e.director.active(), "brief reverse tap takes over between ticks");

  for (Key k : {wKey, aKey, sKey, dKey, up, left, down, rightKey, space, reverseKey}) {
    tap(w, demo);
    // S or Down at rest backs up at once (src/ReverseInput.hpp); while moving they brake.
    const bool back = k.code == 1 || k.code == 125,
               rest = std::fabs(e.motion.player().speed) < reverseinput::kStill;
    press(w, k);
    e.step();
    Controls c = e.controls;
    check(!e.opt.demo && c.throttle == (k.code == 13 || k.code == 126 || (back && rest)) &&
              c.brake == (back && !rest) &&
              c.turn == int(k.code == 2 || k.code == 124) - int(k.code == 0 || k.code == 123) &&
              c.handbrake == (k.code == 49) && c.reverse == (k.code == 15 || (back && rest)),
          "manual takeover, keyboard mapping and arrows");
    release(w, k);
    e.step();
    check(!tour::takeover(e.controls), "key-up releases control");
  }
  shifted(w, tourKey);
  press(w, left);
  e.step();
  check(!e.director.active() && !e.opt.demo && e.controls.turn == -1, "steering takes tour");
  release(w, left);

  feelChecks(w, v);
  [v setGameActive:NO];
}

// Observe the real MTKView timer and forward every draw to the production delegate.
// A hidden layer can draw without the compositor reporting any presentations.
@interface Meter : NSObject <MTKViewDelegate> {
@public
  std::vector<double> draws, presented;
}
@end
@implementation Meter
- (void)mtkView:(MTKView *)view drawableSizeWillChange:(CGSize)size {
  [(PearlView *)view mtkView:view drawableSizeWillChange:size];
}
- (void)drawInMTKView:(MTKView *)view {
  id<CAMetalDrawable> d = view.currentDrawable;
  if (d) {
    draws.push_back(CACurrentMediaTime());
    [d addPresentedHandler:^(id<MTLDrawable> drawable) {
      if (drawable.presentedTime > 0) {
        @synchronized(self) { self->presented.push_back(drawable.presentedTime); }
      }
    }];
  }
  [(PearlView *)view drawInMTKView:view];
}
@end

static void intervals(const char *name, std::vector<double> times) {
  if (times.size() < 12) {
    fprintf(stderr, "%s unavailable (%zu timestamps)\n", name, times.size());
    return;
  }
  std::sort(times.begin(), times.end());
  std::vector<double> ms;
  for (size_t i = 11; i < times.size(); ++i)
    ms.push_back(1000 * (times[i] - times[i - 1]));
  std::sort(ms.begin(), ms.end());
  fprintf(stderr, "%s n=%zu p50=%.3f ms p95=%.3f ms mean=%.2f Hz (10 warm-up draws excluded)\n",
          name, ms.size(), ms[ms.size() / 2], ms[ms.size() * 95 / 100],
          ms.size() / (times.back() - times[10]));
}
static void liveDraw(PearlView *v, const Options &options) {
  Engine &e = *v->engine;
  e.prepare(options);
  [v updateCadence:NSProcessInfo.processInfo.thermalState];
  Meter *meter = [Meter new];
  v.delegate = meter;
  fprintf(stderr, "hidden window %.0fx%.0f pt drawable %.0fx%.0f px requested %ld Hz\n",
          v.bounds.size.width, v.bounds.size.height, v.drawableSize.width, v.drawableSize.height,
          (long)v.preferredFramesPerSecond);
  check(NSEqualSizes(v.bounds.size, NSMakeSize(1280, 720)) &&
            NSEqualSizes(v.drawableSize, displayPixels(v)), "native backing size");
  [v setGameActive:YES];
  press(v.window, wKey);
  [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:2]];
  [v setGameActive:NO];
  float stopped = e.time;
  [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.12]];
  check(!e.keys[13] && stopped == e.time && !v->last && !v->accumulated, "no background ticks");
  v.delegate = v;
  intervals("hidden_MTKView_draw", meter->draws);
  @synchronized(meter) { intervals("drawable_presentedTime", meter->presented); }
  check(!meter->draws.empty(), "the live timer draws");
  check(stopped > 0 && e.motion.telemetry().odometer > 0, "live timer drives physics");
}

// Both mapped roads share this node. Check the actual exit centreline, direction
// and distance beyond the junction, so a swerve on the approach can't pass.
static bool onExit(const MapData &map, const Pose &p, int64_t wayID) {
  Vec3 junction{968.23f, 0, -235.50f};
  for (const Way &way : map.ways) {
    if (way.id != wayID) continue;
    bool fromJunction = false;
    for (size_t i = 1; i < way.pts.size(); ++i) {
      Vec3 a = way.pts[i - 1], b = way.pts[i];
      if (length(a - junction) < .01f) fromJunction = true;
      if (!fromJunction) continue;
      Vec3 dir = unit(b - a), delta = p.p - a;
      delta.y = 0;
      float along = std::clamp(dot(delta, dir), 0.f, length(b - a));
      if (length(delta - dir * along) < 3.1f && dot(dir, forward(p.yaw)) > .98f &&
          dot(p.p - junction, dir) > 16)
        return true;
    }
  }
  return false;
}

// S or Down as the single backwards key, through Cocoa key events and the
// production Engine::step: the shared drive in ReverseInputScenario.hpp
// (replayed on Linux by tests/check-reverseinput.sh), then a P takeover.
struct CocoaDriver {
  PearlView *v;
  Engine &e;
  void key(unsigned short code, bool pressed) {
    const Key k = code == 13 ? wKey : code == 1 ? sKey : code == 15 ? reverseKey : code == 49 ? space : down;
    pressed ? press(v.window, k) : release(v.window, k);
  }
  void step() { e.step(); }
  Pose pose() const { return e.motion.player(); }
  Controls controls() const { return e.controls; }
  int gear() const { return e.motion.telemetry().gear; }
  bool held() const { return e.holdAtStart; }
  void restart() { ::restart(v.window); }
  void blur() {
    AppDelegate *delegate = (AppDelegate *)v.window.delegate;
    [delegate windowDidResignKey:[NSNotification notificationWithName:NSWindowDidResignKeyNotification
                                                               object:v.window]];
    [v setGameActive:YES];
    v.paused = YES;
  }
};
static void reverseChecks(PearlView *v) {
  Engine &e = *v->engine;
  Options o;
  o.pose = true;
  o.start.p = {989.72f, 0, -227.30f};
  o.start.yaw = -67.41f * pearlPi / 180;
  e.prepare(o);
  CocoaDriver d{v, e};
  reversecheck::run(d, check);
  fprintf(stderr, "reverse drive hits=%d on_road=%d\n", e.motion.telemetry().hits, e.motion.telemetry().onRoad);
  check(!e.motion.telemetry().hits, "reverse drive without collisions");
  // P drives off; S takes over, brakes while moving, then backs up in the same hold.
  tap(v.window, demo);
  for (int i = 0; i < 240; ++i) e.step();
  const Pose moving = e.motion.player();
  press(v.window, sKey);
  check(!e.opt.demo, "S takes over P between ticks");
  e.step();
  check(moving.speed > reverseinput::kStill && e.controls.brake == 1 && !e.controls.reverse,
        "S brakes the moving car it took over");
  int n = 0;
  while (n < 600 && !(e.motion.player().speed < -.5f)) {
    e.step();
    ++n;
  }
  fprintf(stderr, "P takeover: %.3f m/s, backing after %d ticks\n", moving.speed, n);
  check(e.motion.telemetry().gear == -1 && e.motion.player().speed < -.5f, "S after the P takeover backs up");
  release(v.window, sKey);
  e.step();
  check(e.holdAtStart && !tour::takeover(e.controls), "releasing S parks under manual control");
  // Reverse to P: P taken while still rolling backwards brakes to a stop with no
  // thrust, keeps P selected, then drives forwards without any further key.
  auto pTakesReverse = [&](std::initializer_list<Key> back, const char *how) {
    for (Key k : back) press(v.window, k);
    int ticks = 0;
    while (ticks < 900 && !(e.motion.telemetry().gear == -1 && e.motion.player().speed < -3)) {
      e.step();
      ++ticks;
    }
    const float rolling = e.motion.player().speed;
    check(e.motion.telemetry().gear == -1 && rolling < -3, how);
    for (Key k : back) release(v.window, k);
    tap(v.window, demo); // before the next tick
    check(e.opt.demo, "P selected while rolling backwards");
    // Commanded pedals switch at once; the applied pedals slew (Motion), so the
    // residual reverse thrust may briefly add speed. Bound that transient, then
    // require braking that never speeds up, down to a true stop before thrust.
    const Pose from = e.motion.player();
    bool braked = true, faster = false;
    float last = rolling, lowest = rolling;
    int stop = 0, drained = -1;
    while (stop < 600 && e.motion.player().speed < 0) {
      e.step();
      ++stop;
      braked &= e.controls.brake == 1 && e.controls.throttle == 0 && !e.controls.reverse &&
                !e.controls.handbrake && e.opt.demo;
      const auto &t = e.motion.telemetry();
      if (drained < 0 && t.throttle == 0 && t.brake == 1) drained = stop;
      const float s = e.motion.player().speed;
      if (drained >= 0) faster |= s < last - 1e-4f;
      lowest = std::min(lowest, s);
      last = s;
    }
    const Pose rest = e.motion.player();
    const float backed = -dot(rest.p - from.p, forward(from.yaw));
    fprintf(stderr, "%s: %.3f m/s, pedals applied after %d ticks, lowest %.3f m/s, stopped after %d ticks, %.2f m back\n",
            how, rolling, drained, lowest, stop, backed);
    check(braked, "P commands full brake, zero throttle, no reverse every tick until stopped");
    check(drained > 0 && drained <= 24, "applied pedals reach zero throttle and full brake within 0.2 s");
    check(!faster, "P never faster backwards once the pedals are applied");
    check(lowest > rolling - .5f, "reverse overshoot after P under 0.5 m/s");
    check(backed > 0 && backed < 3, "P stops within 3 m backwards");
    check(stop <= 300, "P stops the reverse within 2.5 s");
    check(rest.speed == 0 && e.controls.throttle == 0 && e.opt.demo,
          "P reaches a true stop (signed speed 0) with no thrust and stays selected");
    for (int i = 0; i < 360; ++i) e.step();
    const Pose off = e.motion.player();
    fprintf(stderr, "P after reverse: gear=%d speed=%.3f forward=%.3f m\n", e.motion.telemetry().gear,
            off.speed, dot(off.p - rest.p, forward(rest.yaw)));
    check(e.opt.demo && e.motion.telemetry().gear > 0 && off.speed > .5f &&
              dot(off.p - rest.p, forward(rest.yaw)) > 1,
          "P drives forwards after stopping the reverse, no manual throttle");
    tap(v.window, demo); // back to manual
    press(v.window, space);
    for (int i = 0; i < 600 && e.motion.player().speed != 0; ++i) e.step();
    release(v.window, space);
    e.step();
  };
  pTakesReverse({sKey}, "S alone backs up before P");
  pTakesReverse({reverseKey, wKey}, "R+W backs up before P");
}

static void driveChecks(PearlView *v, const std::string &out) {
  Engine &e = *v->engine;
  NSWindow *w = v.window;
  [v setGameActive:YES];
  v.paused = YES; // deterministic ticks below, no wall time during readback
  MTLTextureDescriptor *desc = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:v.colorPixelFormat width:v.drawableSize.width
                                 height:v.drawableSize.height mipmapped:NO];
  desc.storageMode = MTLStorageModeShared;
  desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
  id<MTLTexture> target = [v.device newTextureWithDescriptor:desc];
  std::ofstream csv(out + "/manual.csv");
  csv << "route,tick120,seconds,x_m,z_m,yaw_deg,speed_mps,metres,gear,throttle,brake,turn,handbrake,reverse,on_road,hits,frame_png\n";
  Pose approach{}, straight{};
  for (bool turn : {false, true}) {
    // One initial placement per run. Subsequent changes come exclusively from
    // Cocoa key events and the same fixed steps as drawInMTKView.
    Options o;
    o.pose = true;
    o.start.p = {989.72f, 0, -227.30f};
    o.start.yaw = -67.41f * pearlPi / 180;
    e.prepare(o);
    int tick = 0;
    bool clean = true;
    auto record = [&](const char *name = "") {
      Pose p = e.motion.player();
      const auto &t = e.motion.telemetry();
      const auto &c = e.controls;
      float yaw = p.yaw * 180 / pearlPi;
      csv << (turn ? "185" : "182") << ',' << tick << ',' << tick / 120.0 << ','
          << p.p.x << ',' << p.p.z << ',' << yaw << ',' << p.speed << ',' << t.odometer
          << ',' << t.gear << ',' << c.throttle << ',' << c.brake << ',' << c.turn << ','
          << c.handbrake << ',' << c.reverse << ',' << t.onRoad << ',' << t.hits << ',' << name << '\n';
      if (*name) {
        fprintf(stderr, "exit=%d tick=%d x=%.3f z=%.3f heading=%.2f speed=%.3f m/s metres=%.3f hits=%d %s\n",
                turn ? 185 : 182, tick, p.p.x, p.p.z, yaw, p.speed, t.odometer, t.hits, name);
        @autoreleasepool {
          check(target && renderStill(e.renderer, target, e.frame()) &&
                    savePNG(target, out + "/" + name), "full-colour game frame");
        }
      }
      return p;
    };
    auto advance = [&](int end, const char *name = "") {
      while (tick < end) {
        if (e.opt.demo || e.opt.tour || e.director.active()) {
          fprintf(stderr, "Unexpected hands-free mode in manual run\n");
          std::exit(1);
        }
        e.step();
        ++tick;
        clean &= e.motion.telemetry().onRoad && e.motion.telemetry().hits == 0;
        if (tick < end) record();
      }
      return record(name);
    };
    record();
    press(w, wKey);
    advance(145);
    release(w, wKey);
    Pose common = advance(240, turn ? "approach-185.png" : "approach-182.png");
    check(common.speed > 7 && e.motion.telemetry().odometer > 9, "moving approach");
    if (turn) {
      check(length(common.p - approach.p) < .001f && common.yaw == approach.yaw &&
                common.speed == approach.speed, "identical position, heading and speed before choice");
      press(w, sKey);
      advance(270);
      release(w, sKey);
      advance(330);
      press(w, dKey);
      advance(540, "turn.png");
      advance(736);
      release(w, dKey);
      advance(765);
      press(w, up);
      advance(860);
      release(w, up);
      Pose exit = advance(1080, "street-185.png");
      check(onExit(e.map, exit, 320747542) && exit.speed > 5 &&
                length(exit.p - straight.p) > 30 && exit.yaw - straight.yaw > 1.5f,
            "right turn reaches Street 185, distinct from straight exit");
    } else {
      approach = common;
      straight = advance(1080, "street-182.png");
      check(onExit(e.map, straight, 320747552) && straight.speed > 3, "straight on Street 182");
      press(w, down);
      Pose stop = advance(1230, "stopped.png");
      check(stop.speed == 0 && e.controls.brake && length(stop.p - straight.p) > .5f,
            "braked from speed to a complete stop");
      release(w, down);
      press(w, reverseKey);
      press(w, wKey);
      Pose back = advance(1350, "reverse.png");
      check(back.speed < -3 && e.motion.telemetry().gear == -1 &&
                dot(back.p - stop.p, forward(stop.yaw)) < -2, "R+W backs up from rest");
      release(w, wKey);
      release(w, reverseKey);
      press(w, space);
      Pose parked = advance(1590, "handbrake.png");
      check(parked.speed == 0 && e.controls.handbrake, "handbrake stops reverse travel");
      release(w, space);
    }
    check(clean, "on road without collisions at every tick");
  }
  csv.close();
  check(bool(csv), "manual trace written");
  reverseChecks(v);
  [v setGameActive:NO];
}

int main(int argc, const char **argv) {
  @autoreleasepool {
    if (argc != 3) return 2;
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    Engine e;
    if (!device || !e.init(device, argv[1], {})) return 1;
    AppDelegate *delegate = [AppDelegate new];
    SoundOutput *output = [SoundOutput new];
    output->audio = (AVAudioEngine *)(id)[QuietEngine new];
    check(e.scene.meshes.empty() && e.scene.objects.empty() && e.scene.barriers.empty() && e.meshCount && e.vertexCount,
          "the source geometry is freed after the upload");
    NSApp.mainMenu = applicationMenu(delegate, [NSString stringWithUTF8String:argv[1]]);
    NSWindow *w = gameWindow({}, delegate);
    check(![w.contentView isKindOfClass:PearlView.class] &&
              ![delegate validateMenuItem:itemFor(NSApp.mainMenu, @selector(gameCommand:), NSInteger(appinput::Command::Tour))] &&
              ![delegate validateMenuItem:itemFor(NSApp.mainMenu, @selector(savePicture:))],
          "while the city is built the window has no game and the menus offer none");
    showGame(w, e, device, delegate, output, {}, nil);
    inputChecks(w, delegate, output);
    menuChecks(w, delegate, argv[2]);
    liveDraw(delegate.view, {});
    Options slow;
    check(capture::parse({"--30fps"}, slow), "parse override");
    liveDraw(delegate.view, slow);
    check(delegate.view.preferredFramesPerSecond == 30, "30 Hz override reaches Metal");
    // Shots and videos prepare each run from its own options: --blue-sky
    // starts blue, the next run without it starts on the normal sky.
    Options blue;
    check(capture::parse({"--blue-sky"}, blue) && blue.blueSky, "parse --blue-sky");
    e.prepare(blue);
    check(e.blueSky && e.frame().blueSky && !e.haze && !e.night, "--blue-sky run starts blue");
    e.prepare(slow);
    check(!e.blueSky && !e.frame().blueSky, "next run without --blue-sky resets the sky");
    driveChecks(delegate.view, argv[2]);
    check(!w.visible && !NSApp.active, "test remained hidden");
    [w close];
    check(delegate.view.paused && !delegate.view.delegate && !output->audio.running, "close suspends output");
    fprintf(stderr, "Driver input failures %d\n", failures);
    return failures ? 1 : 0;
  }
}
