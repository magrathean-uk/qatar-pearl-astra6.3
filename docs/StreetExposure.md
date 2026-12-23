# Blue-sky street exposure

With [B](BlueSky.md) and both image sky and street field loaded, the lighting pass uses the camera position to sample the existing street field. Haze, night and sun heights at or below 0.19 disable the adjustment. The daylight weight reaches one at 0.36. It fades to zero over the last five metres inside the field to avoid a step at the boundary.

The midday23 Pearl trial gives the centre 36% and each corner of a 10 m square 16%. Low sky visibility, nearby buildings and an eye below the roofline raise the gain from 1 to at most 2.38. Sky and daytime scene radiance receive the same RGB multiplier after atmospheric mixing. Already-lit mirror images bypass it.

Reflections are added after the lighting pass. A screen-space hit reads the finished image and already carries the multiplier. The reflected sky, probes, local colours and planar water mirror take it in `develop`, from the same `streetGain`. The upper bound on glass reflections and the thin water film on Street 201 scale with it, so a pane keeps its share of the sky it reflects.

Even in open views, eligible daylight reduces indirect light on upright surfaces and foliage and lifts asphalt. The wall adjustment eases in enclosed streets. Tagged iron covers, lamps, signs, tyres, cloth and interiors receive only the optical gain. No new CPU state, bindings or assets are needed.

Run `hostload run --pool xcode -- bash tests/native-streetexposure.sh` for the Metal arithmetic probe. The existing blue-sky renderer fixture omits the street field. `bash tests/native-streetreflection.sh` draws a chrome and a glass floor under the open sky with a synthetic open field and a closed one. The sky must gain the full 2.38 and the reflected share of it must stay within 8%.

The [daylight comparison](DriveExposureFit.md) records the three drives, held-back clip, trade-offs and route measurements.
