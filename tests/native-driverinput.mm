// One translation unit with the production Cocoa responders, Engine and capture
// helpers. No test code, input injection or extra switch in the shipped binary.
#define main pearlApplicationMain
#include "../src/App.mm"
#undef main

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
    up{126, @"\uF700"}, down{125, @"\uF701"}, left{123, @"\uF702"}, rightKey{124, @"\uF703"};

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

@interface QuitProbe : NSObject
@property(nonatomic) BOOL called;
@property(nonatomic, strong) NSURL *mapURL;
@end
@implementation QuitProbe
- (void)terminate:(id)sender { self.called = YES; }
- (void)openDrivingGuide:(NSMenuItem *)sender { self.mapURL = sender.representedObject; }
@end

static void inputChecks(NSWindow *w, AppDelegate *delegate, SoundOutput *output, NSString *resources) {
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
  tap(w, resetKey);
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
  tap(w, resetKey);
  check(std::abs(e.motion.player().p.x - tour::startX) < .02f, "Delete restores start");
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
  tap(w, resetKey);
  check(!e.opt.causeway && !e.opt.demo && e.holdAtStart, "Delete parks after I");
  tap(w, tourKey);
  [v mouseDragged:drag()];
  e.step();
  check(e.director.active() && e.opt.demo && e.opt.tour, "looking keeps tour running");
  tap(w, resetKey);
  check(!e.director.active() && !e.opt.demo && !e.lookYaw, "reset ends tour");
  tap(w, tourKey);
  tap(w, reverseKey);
  check(!e.opt.demo && !e.director.active(), "brief reverse tap takes over between ticks");

  for (Key k : {wKey, aKey, sKey, dKey, up, left, down, rightKey, space, reverseKey}) {
    tap(w, demo);
    press(w, k);
    e.step();
    Controls c = e.controls;
    check(!e.opt.demo && c.throttle == (k.code == 13 || k.code == 126) &&
              c.brake == (k.code == 1 || k.code == 125) &&
              c.turn == int(k.code == 2 || k.code == 124) - int(k.code == 0 || k.code == 123) &&
              c.handbrake == (k.code == 49) && c.reverse == (k.code == 15),
          "manual takeover, keyboard mapping and arrows");
    release(w, k);
    e.step();
    check(!tour::takeover(e.controls), "key-up releases control");
  }
  tap(w, tourKey);
  press(w, left);
  e.step();
  check(!e.director.active() && !e.opt.demo && e.controls.turn == -1, "steering takes tour");
  release(w, left);

  NSMenu *menu = applicationMenu(delegate, resources);
  QuitProbe *quit = [QuitProbe new];
  NSMenuItem *map = [menu itemAtIndex:1].submenu.itemArray.firstObject;
  check(map.target == delegate && [delegate respondsToSelector:map.action] &&
            map.action == @selector(openDrivingGuide:), "Help menu targets the driving guide");
  map.target = quit;
  check([menu performKeyEquivalent:event(w, {44, @"/"}, NSEventTypeKeyDown, false,
                                        NSEventModifierFlagCommand)] &&
            quit.mapURL.isFileURL && [quit.mapURL.path.lastPathComponent isEqualToString:@"Map.pdf"] &&
            [NSFileManager.defaultManager isReadableFileAtPath:quit.mapURL.path],
        "Command-/ resolves the bundled, readable driving map");
  [menu itemAtIndex:0].submenu.itemArray.firstObject.target = quit;
  check([menu performKeyEquivalent:event(w, {12, @"q"}, NSEventTypeKeyDown, false,
                                        NSEventModifierFlagCommand)] && quit.called &&
            [delegate applicationShouldTerminateAfterLastWindowClosed:NSApp],
        "Command-Q action and last-window termination policy");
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
            NSEqualSizes(v.drawableSize, [v convertSizeToBacking:v.bounds.size]), "native backing size");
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
  if (!meter->draws.empty())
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
    NSWindow *w = gameWindow(e, device, delegate, output);
    inputChecks(w, delegate, output, [NSString stringWithUTF8String:argv[1]]);
    liveDraw(delegate.view, {});
    Options slow;
    check(capture::parse({"--30fps"}, slow), "parse override");
    liveDraw(delegate.view, slow);
    check(delegate.view.preferredFramesPerSecond == 30, "30 Hz override reaches Metal");
    driveChecks(delegate.view, argv[2]);
    check(!w.visible && !NSApp.active, "test remained hidden");
    [w close];
    check(delegate.view.paused && !delegate.view.delegate && !output->audio.running, "close suspends output");
    fprintf(stderr, "Driver input failures %d\n", failures);
    return failures ? 1 : 0;
  }
}
