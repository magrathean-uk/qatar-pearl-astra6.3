# Peter Gostev’s C++ library for The Pearl

**First result**  ·  [A road test on the M3 Pro](Road-surface-test.md) applied the two scales of stone from [Right of Way](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/README.md) to dry asphalt. Limiting the shader to nearby daylight road surfaces lifted the same 4K drive from 27.0 to 41.3 fps. Both runs used the Venezia scene with its baked lighting and live traffic.

## Scope

From 11 December 2026 at 17:37:35 GMT to 13 December at 17:37:35 GMT, [Peter’s public GitHub account](https://github.com/petergpt?tab=repositories) showed 3 repositories with a push among 56 public entries. The [activity sheet](Peter-GitHub-activity.csv) records all 56, including projects outside the cut. The dates below are GitHub push times. Commit totals count commits visible on the default branch in this window.

| Repository | Last push, GMT | Commits | Relevant material |
| --- | --- | ---: | --- |
| [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles/tree/839fc738a85513fc7bd14fb36076029e3d6ac89f) | 12 Dec 23:04 | 7 | [Night Shift](https://github.com/petergpt/cpp-3d-styles/commit/e2d6ae96b71bb85d67202944acaf2f070a372641), [Parkour](https://github.com/petergpt/cpp-3d-styles/commit/978dd27dbc08dc96ce93aa32fdf3aeceb36bef50), [Twelve Steps from the Sea](https://github.com/petergpt/cpp-3d-styles/commit/2656b0e1982ed29365dfab64e54d35ec19e93262) and [a moving enamel example](https://github.com/petergpt/cpp-3d-styles/commit/eaf95cbd064ae80239eb92606503886857b27d9c). |
| [ancient-siege](https://github.com/petergpt/ancient-siege/tree/09148541df97130a59c628d1d8b5991fb8c25549) | 12 Dec 20:33 | 2 | An interactive Three.js world. Useful for visibility, terrain lighting and render tests. |
| [bullshit-benchmark](https://github.com/petergpt/bullshit-benchmark/tree/aabbda1907177f80200b2358d82c5792cd3a2d91) | 13 Dec 13:27 | 3 | [Astra low and max benchmark data](https://github.com/petergpt/bullshit-benchmark/commit/ec4bf61898005c00bfeeb2fcfcc51465b5f01520) and two chart refreshes. No renderer. |

I screened the complete set of **630 recipe records** at the pinned revision and read the guides for **15 longer films**. I checked selected C++ implementations against their guides. The catalogue includes older studies. The dates above apply to repository activity. A fresh push alone cannot establish which model made a scene. The sources checked do not establish Astra 6.3 authorship for every film. No claim here depends on a model credit.

## Where the simulator can benefit

| Scene problem | What the source does | In-game experiment or decision |
| --- | --- | --- |
| Dry road looks flat nearby, sparkles in motion | [Two stone sizes](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/water/chips.hpp#L9-L12) and a [filtered surface](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/water/chips.hpp#L124-L144) preserve slope as the view recedes. | [Keep the specialised shader](Road-surface-test.md). The measured frame-to-frame error at the 95th percentile stayed at six brightness levels in the moving road sample. |
| A lamp can shine through a pole | [Light visibility](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/optics.hpp#L20-L44) tests points across the source. | Cover and uncover a lamp behind a pier at night. Apply the visible fraction to the glow before diffusion. |
| Heavy cars can float on the crown of a bridge | [Wheel contact](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/axles.hpp#L1-L21) accounts for the surface at each wheel. | Tyres on passing traffic were up to 18.5 cm from the rendered surface on a ramp. The Land Cruiser reached 10.3 cm in a braking test on level road. Test grade and suspension separately. |
| Spokes appear to run backwards | [Shutter integration](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/spin.hpp#L1-L17) follows rotation around the hub. | Prioritise nearby moving traffic. Skip work once the wheel fits in a few pixels. |
| Body wear slides across a moving object | [Enamel wear](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/examples/wet-enamel/enamel.hpp#L1-L14) uses the object’s own frame of reference. | Anchor stone and road wear to the road, and use a stable vehicle coordinate for paint and trim. |
| Reflections or a quay disappear as the camera moves | [Quayside lighting](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/twelve-steps-from-the-sea/skyline/lane_light.h) and [shore water](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/twelve-steps-from-the-sea/skyline/water.h) use scene positions. | Compare lamp positions with moving reflections across two drive directions. Match the local light source before colour tuning. |
| A still frame can hide movement faults | [Parkour comparison](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/parkour/reveal/compare.py) pairs matching video frames. | Compare identical camera runs, then check the left and right frames against footage. Our daylight paint check already follows moving road points. |

The [Night Shift collection](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/README.md) contains 291 shots running 23 minutes 44 seconds. Right of Way alone uses 29 shots at 2112 × 880. A player can stop on the bridge, turn round and see the other side. That makes stable 3D detail and consistent light from either side more important than perfecting one angle.

## Other useful studies

- [07c · moving reflections](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/34.json), [72a · car paint](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/253.json) and [75c · glazed façades](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/351.json) cover the changing reflection across a large surface. Check the Land Cruiser shoulder, tower glass and recessed shop fronts with one moving camera.
- [61c · heat shimmer](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/376.json) suggests a distant effect over long exposed roads. It should leave nearby steering cues and visible façades steady. Defer while the missing buildings have a larger effect.
- [126c · wet streets](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/503.json), [127a · glass reflection](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/505.json) and [142b · sodium light](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/skills/code-to-video-cpp/library/recipes/566.json) help separate lit objects, reflections and glare. The film’s wet road and strongly coloured streetlights would be a poor match for the dry reference drive.
- Ancient Siege’s [terrain draw ranges](https://github.com/petergpt/ancient-siege/blob/09148541df97130a59c628d1d8b5991fb8c25549/client/ground-batch.js) avoid geometry uploads as the camera turns. Its [lighting field](https://github.com/petergpt/ancient-siege/blob/09148541df97130a59c628d1d8b5991fb8c25549/client/valley-light.js) gives water and terrain one shared light source. Its [pixel comparison](https://github.com/petergpt/ancient-siege/blob/09148541df97130a59c628d1d8b5991fb8c25549/client/finish-color-witness.js) checks that a visible detail survives the final pass. The last technique is useful for tiny lanterns and railings.

## Film index checked

- [Borrowed Light](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film01/README.md)
- [Automatic](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film02/README.md)
- [Second Impression](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film03/README.md)
- [A Room of One’s Own](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film04/README.md)
- [Fifty-Seventh](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film06/README.md)
- [Concerto for Cellophane](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film08/README.md)
- [Right of Way](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/README.md)
- [Bread](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film11/README.md)
- [Fetch](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film12/README.md)
- [Whale Fall](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film15/README.md)
- [The Trespasser](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film16/README.md)
- [The Battle of the Ford](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film19/README.md)
- [The Flying Bellinis](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film21/README.md)
- [Parkour](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/parkour/README.md)
- [Twelve Steps from the Sea](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/twelve-steps-from-the-sea/README.md)

The pinned [film index](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/README.md) links the full catalogue. The capture covered 6,584 files in the C++ repository tree. I checked the Git object identities of 5,248 selected source and catalogue files. I did not watch every six-second clip or run third-party builds.
