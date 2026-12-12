// Preview tool: renders the cockpit view and exterior sheets to PPM for manual review. Not part of the check run.
// usage: vehicles-view <outdir>
#include "../src/Vehicles.hpp"
#include "../src/VehiclesView.hpp"
#include <cstdio>
using namespace pearl;
using namespace pearl::vehview;
int main(int argc, char** argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  Scene sc; Fleet fl; buildVehicles(sc, fl);
  const float fov = vehicles::kFovDeg * 3.14159265f / 180.f;
  { // cockpit, 16:9, straight ahead
    int W = 1280, H = 720; Image im(W, H); im.sky({}); Camera cam; cam.p = vehicles::kEye; cam.fov = fov; cam.p.y = 1.635f;
    ground(im, cam, float(W) / H);
    Instance cab; cab.mesh = fl.cabin; cab.p = {0, 0, 0}; draw(im, sc.meshes[fl.cabin], cab, cam, float(W) / H, 0);
    Instance st; st.mesh = fl.steering; st.p = {-0.45f, 1.18f, -0.44f}; st.pitch = -0.436f; draw(im, sc.meshes[fl.steering], st, cam, float(W) / H, 1);
    im.save(dir + "/cockpit-front.ppm");
    for (int k = 1; k < 5; k++) {
      Image j(W, H); j.sky({}); Camera c2 = cam; c2.yaw = (k == 1 ? -1.57f : k == 2 ? 1.57f : k == 3 ? 3.14159f : 0.f); c2.pitch = k == 4 ? 0.55f : 0.f; ground(j, c2, float(W) / H);
      draw(j, sc.meshes[fl.cabin], cab, c2, float(W) / H, 0); draw(j, sc.meshes[fl.steering], st, c2, float(W) / H, 1);
      j.save(dir + "/cockpit-" + std::to_string(k) + ".ppm");
    }
  }
  { // exterior sheet: each style, 3/4 front and 3/4 rear
    int W = 1600, H = 900; for (int rear = 0; rear < 2; rear++) { Image im(W, H); im.sky({});
      Camera cam; cam.fov = 0.6f; cam.p = {0, 1.6f, 0}; cam.pitch = -0.04f; ground(im, cam, float(W) / H);
      for (uint32_t s = 0; s < 8; s++) {
        float col = float(s % 4), row = float(s / 4);
        Instance b; b.mesh = fl.body[s]; b.p = {(col - 1.5f) * 6.6f, 0, -34.f - row * 11.f}; b.yaw = rear ? 3.14159f - 0.6f : -0.6f + 0.0f; b.tint = vehicles::paintColour(s, 3 + s * 5);
        draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, int(s) * 10);
        Instance t = b; t.mesh = fl.extra[vehicles::kTrim + s]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, int(s) * 10 + 1);
        for (int w = 0; w < 4; w++) { Vec3 wc = vehicles::wheelCentre(vehicles::spec(s), w); Pose p; p.p = b.p; p.yaw = b.yaw; Instance wi; wi.mesh = fl.wheels[s]; wi.p = vehicles::carToWorld(p, wc); wi.yaw = b.yaw + (wc.x < 0 ? 3.14159f : 0.f); draw(im, sc.meshes[wi.mesh], wi, cam, float(W) / H, int(s) * 10 + 2); }
      }
      im.save(dir + (rear ? "/exterior-rear.ppm" : "/exterior-front.ppm"));
    }
    // single large LC300 close-ups
    for (int v = 0; v < 3; v++) { Image im(W, H); im.sky({}); Camera cam; cam.fov = 0.7f; cam.p = {0, 1.5f, 0}; cam.yaw = 0; cam.pitch = -0.07f; ground(im, cam, float(W) / H);
      float yaw = v == 0 ? -0.55f : v == 1 ? 3.14159f + 0.55f : 1.5708f; float dist = v == 2 ? 9.5f : 8.f;
      Instance b; b.mesh = fl.body[1]; b.p = {0, 0, -dist}; b.yaw = yaw; b.tint = {0.93f, 0.93f, 0.91f}; draw(im, sc.meshes[b.mesh], b, cam, float(W) / H, 0);
      Instance t = b; t.mesh = fl.extra[vehicles::kTrim + 1]; t.tint = {1, 1, 1}; draw(im, sc.meshes[t.mesh], t, cam, float(W) / H, 1);
      for (int w = 0; w < 4; w++) { Vec3 wc = vehicles::wheelCentre(vehicles::spec(1), w); Pose p; p.p = b.p; p.yaw = b.yaw; Instance wi; wi.mesh = fl.wheels[1]; wi.p = vehicles::carToWorld(p, wc); wi.yaw = b.yaw + (wc.x < 0 ? 3.14159f : 0.f); draw(im, sc.meshes[wi.mesh], wi, cam, float(W) / H, 2); }
      im.save(dir + "/lc300-" + std::to_string(v) + ".ppm"); }
  }
  std::printf("meshes %zu\n", sc.meshes.size()); size_t tv = 0, tt = 0; for (auto& m : sc.meshes) { tv += m.v.size(); tt += m.i.size() / 3; } std::printf("vertices %zu triangles %zu\n", tv, tt);
  return 0;
}
