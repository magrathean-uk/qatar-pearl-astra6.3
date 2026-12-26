# Sky image-based lighting

Copy `assets/sky/` to `resourceDir/sky/`. In Objective-C++ include `Sky.hpp` and call `pearl::loadSky(device, resourceDir, textures)`. It returns false for a missing or incorrectly sized asset, without changing `textures`. Bind `textures.specular` and `textures.diffuse` as shader-read textures. Include `Sky.metal.h` in the Metal source and call:

```metal
float3 background = pearlSkySpecular(specularSky, cameraRay, frameSun, 0.0);
float3 reflection = pearlSkySpecular(specularSky, reflect(-surfaceToCamera, normal), frameSun, perceptualRoughness);
float3 diffuse = pearlSkyDiffuse(diffuseSky, normal, frameSun) * albedo;
```

`cameraRay` points from the camera into the scene and `surfaceToCamera` points from the surface to the camera. `frameSun` is the normalised direction towards the sun, in the shared +x east, +y up, +z south world. Multiply specular by the renderer's split-sum BRDF/Fresnel term; the maps do not include a BRDF LUT. Diffuse is irradiance divided by pi. Both include the sun: avoid counting the solar disc twice when adding a separate direct light. The textures are linear HDR, not sRGB. Apply scene exposure and tone mapping after lighting; do not clamp before that.

The panorama is equirectangular: u = atan2(z,x)/(2*pi)+0.5, v = acos(y)/pi. The brightest input pixel determines the source sun at (0.61082757, 0.65433359, 0.44579956), approximately 40.9 degrees altitude. The shader aligns azimuth and warps altitude while keeping the horizon and zenith fixed. This is an approximation to a changing atmosphere, and near/below-horizon solar positions are clamped to 0.01 radians. The prefiltered maps are rotated/warped with the sky; changing altitude does not recompute the convolution. The photograph contains a visible star-shaped solar flare, and the lower hemisphere is part of the source image.

The 11 RGBA16F specular levels use perceptual roughness 0.0 through 1.0 in steps of 0.1; level zero is the sky. Diffuse is 128x64. Each raw file is tightly packed, little-endian RGBA half floats, top row first, with alpha one. Total size is about 5.4 MiB. The input's 95th-percentile linear luminance (0.43651) is scaled to 0.1, with a peak-preserving cap at 60000; the resulting scale is 0.22909. This is relative scene radiance, not a photometric calibration. Preserve the source colour, exposure and horizon when making artistic adjustments.

To regenerate on a Linux compute node, compile `tools/sky/prefilter.cpp` with `g++ -O3 -std=c++26 -fopenmp`, create an output directory, and run `OMP_NUM_THREADS=8 ./prefilter tools/sky/dome.hdr output`. It decodes Radiance RGBE, builds a solid-angle weighted source pyramid, and uses footprint-filtered Hammersley GGX (512 samples) and cosine-weighted diffuse (1024 samples). This is an offline operation; do not run it on the render thread. The source panorama must use the documented `-Y +X` RGBE scanline form. The shader constant must be updated if the source changes; the tool prints the measured sun and scale.
