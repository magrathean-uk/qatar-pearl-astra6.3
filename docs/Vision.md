# Offline comparison of the Pearl drives

The first comparison uses the 16 matched cameras in preview3. The private results live under `/Volumes/4TB/dev/assets/the-pearl-qatar/survey/vision/`. Start with `summary.md`, `pairs.csv` and `depth/summary.md`. Only the offline measurement tools belong in the repository. No photographs, model files, Python dependencies or network calls enter the simulator.

## Where to look first

The films differ in daylight, colour processing and exposure. A single brightness change would push one district further from its reference. Match framing first, then compare the same surfaces in each neighbourhood.

| Preview3, median by camera | Qanat | Abraj |
|---|---:|---:|
| Static pixel agreement | 73.5% | 58.0% |
| Road IoU | 78.4% | 41.6% |
| Building IoU | 72.8% | 37.0% |
| Road luma difference | +0.6 | +31.5 |
| Building luma difference | −14.5 | +68.0 |
| Building luma IQR difference | −17.7 | −3.2 |
| Vegetation luma difference | −3.3 | +35.0 |
| Sky luma difference | −6.6 | −14.7 |

Differences are render minus film in 8-bit display values. These are medians of paired differences. Subtracting the two separately reported medians can give a different number.

- **Qanat.** Start with q290 and q304. Road IoU is 81.6% and 90.4% respectively. Building luma changes from −19.7 to +15.5 between those views. Check the balance of sunlit and shaded walls before applying a façade tint. Across Qanat, the render assigns 35.2% of the frame to sky against 18.7% in the film. At q314 temporary green screening and tree canopy occlude the real right frontage. Do not infer permanent geometry from that obstruction.
- **Abraj.** Median road coverage falls from 17.2% to 9.4%, while vegetation rises from 7.1% to 18.7%. Inspect e3208 first. An overhead slab crosses the top of the render and is absent from the corresponding photograph. Road IoU is 24.0% and the rightmost road edge is 455 pixels left of the film's on the common grid. Check the deck, camera and adjacent carriageways before changing the lighting. The rendered road is 34 luma levels darker at e3208 despite the brighter route median.
- **Interpretation.** Camera auto-exposure, different white balance, residual lens distortion, local occlusions and the model's response to synthetic surfaces can change the labels and colours. Sky highlights clip in some real views. No exposure normalisation or simulation-specific fine-tuning was applied. The measurements describe display appearance. They cannot establish physical material reflectance.

## Segmentation and framing

[SegFormer B5 Cityscapes](https://huggingface.co/nvidia/segformer-b5-finetuned-cityscapes-1024-1024/tree/2c6f153e4c23c229e2fa2b188eb250607e030cd8) runs on the full field at 1280 × 720 with the checkpoint's RGB normalisation. Keeping 16:9 avoids stretching to a square. The model's logits are bilinearly interpolated to each original image size before argmax. PNGs in `masks/real` and `masks/sim` contain raw one-channel training IDs 0–18, in the order recorded in `segmentation.json`. No palette is needed.

| File | How to read it |
|---|---|
| `classes.csv` | 608 rows, one per source, view and class at native resolution. Frame fraction, percentage of each half occupied, share of class pixels on each side, and per-channel quartiles and IQR. Includes cars, people and all other dynamic labels. |
| `pairs.csv` | 176 rows, one per view and static class. Common 1280 × 720 grid, nearest-neighbour IDs and Lanczos RGB. Exclude the union of IDs 11–18 in either view, including parked vehicles. Area bias is in percentage points of the remaining area. The colour columns use only the class intersection. RGB MAE averages absolute per-channel pixel errors there. |
| `frames.csv` | Agreement is the fraction of retained pixels with matching labels. Mean IoU averages classes with non-empty unions equally. Micro IoU divides total intersections by total unions. Each file records fractions on 0–1 unless marked pct or pp. |
| `routes.csv` | All views, then q and e separately. Native frame coverage includes all views. IoU skips empty unions. Colour and edge medians require at least 1,000 intersection pixels per view. Blank cells indicate missing evidence. |
| `segmentation.json`, `packages.txt` | Model revision, digests, source paths and hashes, network dimensions, Slurm job, device and installed versions. |

Display luma Y′ = 0.2126 R′ + 0.7152 G′ + 0.0722 B′. IQR = p75 − p25. IoU = intersection divided by union. Dice = twice the intersection divided by the two areas added together. For each column with class support in both images, compare the first and last labelled row. Repeat horizontally per supported row. The signed median gives boundary bias, positive right or down. MAE records mean absolute displacement. `top_lines` counts common columns for top and bottom, `left_lines` common rows for left and right. Disconnected regions can move these outer edges substantially. They need visual inspection before interpreting them as a lane or a kerb.

## Depth and pose

[DA3 Nested Giant Large](https://huggingface.co/depth-anything/DA3NESTED-GIANT-LARGE/tree/8615eefb62f2db4f8d6ebaa59160086981672829) uses the [pinned network implementation](https://github.com/ByteDance-Seed/Depth-Anything-3/tree/3d835ec1a5802d64a8b8b15f817a1ab54809bfe4). Both the any-view and metric branches run together. The unused Gaussian export modules are omitted. All remaining weights are loaded strictly, including tied parameters. No survey poses are given to the forward pass.

The two key batches contain seven Qanat and nine Abraj cameras, ordered by time. The raw Qanat 290–310 s chord measured 148.73 m against 164.49 m in [the registered survey](Survey.md), an error of −9.6%. Abraj 3196–3204 s measured 114.01 m against 146.45 m, an error of −22.2%. A separate CPU float32 run gave 147.48 m and 109.87 m. The network's estimated 3D camera displacements include vertical motion. The published survey chords use east and south only. Neither is integrated travel along the road.

The dense run covers 114 distinct timestamps. Each district has two overlapping windows, starting at 290 and 303 s or 3188 and 3201 s. Each window samples 31 views over 15 seconds. Abraj has an exact 0.5 s cadence. At 3 Hz the nearest Qanat frames alternate 2/3 and 1/3 s. Each window includes one additional registered view outside it, bringing the batch to 32. The extra times are 310, 300, 3204 and 3196 s respectively. Never concatenate the independently predicted coordinate systems.

On Qanat, scaling the key sequence by 1.1060 gave errors from −2.9% to +1.8% on the other five spans. The first dense window had up to 4.5% error on those checks. In Abraj, changing temporal context moved the raw 3196–3204 s estimate from 114.01 m in the key sequence to 130.52 m and 146.96 m in the two dense windows. The final window's small error does not establish reliable scale on the rest of the route. Use the registered survey for map dimensions.

Each `depth/*.npz` opens with NumPy and `allow_pickle=False`. Arrays follow the frame order in `frame_ids` and `seconds`.

- `depth_m`, `confidence` and `sky` have shape N × 252 × 448. Use the inverse of the Boolean sky mask before any statistics or unprojection. DA3 fills sky with artificial depth and confidence. Raw confidence is not a probability.
- `intrinsics` is N × 3 × 3 on the 448 × 252 grid. `extrinsics` is world-to-camera N × 3 × 4. Camera axes are right, down and forward. Camera centres are −R⁻¹t in `camera_centres_m`. Unproject a non-sky pixel with `X = solve(R, depth_m[v,u] * solve(K, [u,v,1]) - t)` after selecting its frame. The result is in that batch's local space.
- `metric_scale` is DA3's internal factor, already applied. `survey_K` and `survey_k1` preserve the independent lens fit at this resolution. The inputs retain the original radial distortion, especially noticeable at Abraj's edges. Use the predicted intrinsics when unprojecting the predictions.
- `anchor_s` records the first and last available registered timestamps in a batch. `survey_scale` divides their reference chord by their raw predicted chord. `survey_depth_m` and `survey_extrinsics` apply that single factor to depth and camera translations. Keep each depth array paired with its own extrinsics. This corrects global scale only. There is no map origin or orientation fit.
- `depth/trajectory.csv` retains the raw errors and marks anchor spans separately from checks at other timestamps. Fitted spans agree by construction. Abraj has no third published position for a held-out scale check. `depth/cameras.csv` lists each estimated camera, focal lengths, world-to-camera coefficients and non-sky statistics. `depth/depth.json` identifies the source samples, batches, model, code and device.

## Reproduction checks

Two one-GH200 runs produced byte-identical masks, CSVs and segmentation summaries. The independent Linux CPU inference differed at 532 of 37,785,600 class pixels. Recomputing the GPU tables from the same masks on Linux x86-64 changed no frame scores and changed individual numerical cells by at most 0.000046. Six compressed depth archives were reopened on Linux and their transferred SHA-256 digests matched. The four Slurm jobs finished successfully in 28, 36, 47 and 29 seconds of allocated time. This excludes queueing, installation and file transfer.

## Repeat on AIRR Phase 2

Use the existing AIRR connection and private scratch directory. From the repository root, choose fresh local result directories. Paths for the renders are relative to the asset root.

```bash
root=/Volumes/4TB/dev/assets/the-pearl-qatar
bash tools/vision/run-airr.sh "$root" seg "$root/survey/vision-next" builds/preview3/survey
bash tools/vision/run-airr.sh "$root" dense "$root/survey/vision-next-geometry"
```

Use `keys` in place of `dense` for just the two key sequences. Reuse existing real depth for subsequent renderer comparisons. The 16 render names are q290, q294, q300, q304, q310, q314, q318, e3188, e3196, e3199, e3200, e3202, e3204, e3208, e3212 and e3216, each with a .png extension. Video 01 uses Q_ followed by four digits at 3 Hz. Video 03 uses five digits at 4 Hz. See [Survey.md](Survey.md) for how the photographs were extracted.

The launcher sends a tar stream with the selected stills and scripts only. It caps the stills at 64 MiB per upload. It verifies image hashes on Linux, uses the private `$SCRATCH/pearl-vision` environment with cray-python 3.11.7 and CUDA 12.6, and runs one ten-minute maximum, one-GH200 Slurm job per command via `sbatch --wait` and `srun`. After the results have been sent, it removes the run folder with the uploaded stills from the scratch directory. A failed run keeps the folder and prints its path; delete it by hand once the logs have been read, together with any `run-*` folders from before this clean-up. The login host obtains the public files anonymously. `fetch.py` checks pinned Git blob IDs, sizes and LFS SHA-256 hashes, including reused weights. The compute job runs offline. No account, hosted inference API or paid service is required for the models.

`prepare.sh` installs only what is listed with a SHA-256 digest: uv itself on aarch64, the two PyTorch wheels, and every package in `tools/vision/seg.txt` and `da3.txt`, also those the others need. Both files are for Python 3.11 and later on either platform. To change a version, edit `seg.in` or `da3.in` and run the command at the top of the `.txt` file in `tools/vision`, `seg.txt` first. The lists were resolved for 13 December 2026. The measurements above were made before they existed; `packages.txt` in each result records what was installed.

The Linux job runs `test_vision.py` first. The tests also run directly with Python, NumPy and Pillow. For the fallback, use a dedicated Hostman work directory named `pearl-vision`, with the scripts, `seg.txt` and `da3.txt` in `src`. Run `bash src/prepare.sh seg` under Linux x86-64 Python 3.12. Unpack the tar from `frames.py ROOT seg` into `input`. Run `env/bin/python src/segment.py input results --device cpu`, then `env/bin/python src/measure.py input results`. For the depth fallback, prepare `da3-memory`, unpack `frames.py ROOT keys` into `input` and run `PYTHONPATH="$PWD/da3/src" env/bin/python src/depth.py input results/depth --device cpu --mode keys --in-memory`. This keeps the large verified checkpoint in RAM while loading. No model inference runs on the Mac.
