# Baseline results

Measured with `r-tp0-bench` and `tools/baseline/` (see docs/pages/testing.md). Each table says what its numbers are;
all runs on one machine, one stream at a time.

**The sets** (`fetch.sh`, `prepare.py`): `libri_clean` is LibriSpeech test-clean, read English speech without noise
(10 files, 957 s); `libri_babble_*` and `libri_cafe_*` are the same files with crowd babble or DEMAND café noise mixed
in at 10 or 0 dB signal-to-noise ratio (0 dB: the noise is as loud as the speech); `ami_close` / `ami_far` are
meeting speech from the AMI corpus through a headset or a room microphone; `tts_baseline` is Windows voices speaking
`tts_script.tsv`; `fleurs_af` is Afrikaans from FLEURS, translated to English by Whisper.

**WER** is the word error rate against the reference transcript, after OpenAI Whisper's English normaliser (jiwer):
(substituted + deleted + inserted words) / reference words; lower is better. **BLEU** (sacrebleu) scores the
translation against the English reference; higher is better.

## Issue #51: noise reduction before the detector (2026-12-12)

Model: Whisper small (`ggml-small-q5_1.bin`), English forced except on FLEURS; detector at its defaults (OS-CFAR 25%,
300-3400 Hz band filter). Four networks, run offline on the sets (`tools/baseline/denoise/`), each output aligned with
its input (delay taken out):

- **RNNoise** 0.2 (BSD-3-Clause; C, 48 kHz, so 16 -> 48 -> 16 kHz around it)
- **DeepFilterNet** 3 (MIT / Apache-2.0; its `deep-filter` 0.5.6, 48 kHz)
- **GTCRN** (MIT; streaming ONNX model trained on DNS3, 16 kHz)
- **DTLN** (MIT; two ONNX models, 16 kHz)

The runs (`matrix.sh`):

- `orig`: the sets as they are (today's pipeline).
- `<net>-cfar-only`: the CFAR hears the denoised audio; Whisper gets the original audio, cut at the same times.
- `<net>-both`: the CFAR and Whisper both hear the denoised audio.
- `vad-<orig|net>`: no CFAR. Each whole file goes to Whisper in one call and whisper.cpp's own speech detector
  (Silero VAD v5.1.2) keeps the speech. **Not a live result**: Whisper hears minutes of audio at once, with all its
  context, and its text would appear only at the end. It shows what the clip cutting costs, not a live option.

### WER per set

WER % (substituted / deleted / inserted words); lower is better.

| run | libri_clean | libri_babble_10 | libri_babble_0 | libri_cafe_10 | libri_cafe_0 | ami_close | ami_far | tts_baseline |
|---|---|---|---|---|---|---|---|---|
| orig | 12.3 (103/115/82) | 66.5 (142/1455/19) | 99.3 (29/2385/0) | 47.5 (156/972/26) | 98.4 (9/2381/0) | 57.2 (136/1289/18) | 86.9 (107/2082/3) | 5.8 (3/4/0) |
| rnnoise-cfar-only | 11.4 (97/107/74) | 23.3 (224/207/134) | 76.5 (560/1260/38) | 11.4 (123/79/76) | 26.9 (393/153/107) | 55.1 (121/1254/14) | 85.0 (93/2046/3) | 5.8 (3/4/0) |
| deepfilternet-cfar-only | 11.9 (101/107/82) | 17.7 (189/112/128) | 72.6 (780/925/60) | 10.4 (123/70/60) | 26.4 (377/158/106) | 54.1 (132/1221/11) | 90.0 (64/2201/3) | 5.8 (3/4/0) |
| gtcrn-cfar-only | 10.6 (87/103/68) | 24.5 (221/247/128) | 80.5 (529/1403/23) | 10.9 (114/77/75) | 42.5 (427/513/92) | 53.9 (151/1197/10) | 81.8 (104/1956/3) | 5.8 (3/4/0) |
| dtln-cfar-only | 12.2 (102/111/83) | 20.6 (193/158/150) | 74.5 (648/1096/66) | 11.8 (127/88/72) | 30.1 (388/211/132) | 53.7 (137/1198/20) | 84.4 (76/2048/3) | 5.8 (3/4/0) |
| rnnoise-both | 11.1 (97/102/71) | 31.2 (364/220/173) | 86.7 (966/1117/25) | 15.9 (197/92/98) | 42.7 (683/227/128) | 56.7 (138/1279/12) | 86.4 (91/2084/3) | 5.8 (4/3/0) |
| deepfilternet-both | 12.2 (107/97/93) | 25.3 (283/129/202) | 84.2 (1020/966/59) | 12.4 (138/80/84) | 33.1 (502/199/104) | 56.0 (168/1227/17) | 91.5 (73/2230/3) | 5.8 (3/4/0) |
| gtcrn-both | 11.9 (92/98/99) | 29.1 (312/261/133) | 88.4 (561/1573/14) | 13.5 (159/79/89) | 51.3 (547/598/102) | 55.6 (160/1229/13) | 82.5 (121/1957/2) | 5.8 (3/4/0) |
| dtln-both | 12.0 (104/108/79) | 24.6 (287/152/158) | 84.6 (839/1153/64) | 13.0 (152/89/75) | 43.7 (550/383/129) | 54.0 (191/1151/20) | 87.7 (90/2118/3) | 8.3 (4/6/0) |
| vad-orig | 2.5 (49/8/4) | 4.7 (91/13/9) | 73.2 (503/1091/185) | 3.0 (54/11/8) | 12.1 (209/44/41) | 26.0 (148/475/32) | 34.6 (208/629/36) | 2.5 (3/0/0) |
| vad-rnnoise | 2.4 (48/7/4) | 9.7 (171/36/29) | 93.7 (751/1246/279) | 4.2 (83/14/4) | 29.5 (510/135/73) | 26.5 (152/491/26) | 42.7 (385/670/22) | 2.5 (3/0/0) |
| vad-deepfilternet | 2.6 (51/8/4) | 10.0 (147/75/21) | 98.0 (967/914/500) | 3.7 (70/17/3) | 20.3 (324/128/41) | 30.8 (167/587/22) | 60.1 (166/1340/10) | 2.5 (3/0/0) |
| vad-gtcrn | 2.5 (49/9/3) | 7.1 (128/24/21) | 104.3 (741/1371/423) | 3.9 (71/15/9) | 21.2 (337/122/56) | 28.2 (147/536/27) | 37.6 (255/658/36) | 2.5 (3/0/0) |
| vad-dtln | 2.4 (48/8/3) | 7.1 (124/15/33) | 90.5 (1438/267/494) | 4.0 (73/16/7) | 22.2 (403/82/54) | 29.0 (135/580/16) | 60.3 (695/804/22) | 2.5 (3/0/0) |

### Translation

BLEU, FLEURS Afrikaans -> English; higher is better.

| run | fleurs_af |
|---|---|
| orig | 6.4 |
| rnnoise-cfar-only | 6.5 |
| deepfilternet-cfar-only | 6.2 |
| gtcrn-cfar-only | 6.5 |
| dtln-cfar-only | 6.5 |
| rnnoise-both | 6.1 |
| deepfilternet-both | 6.0 |
| gtcrn-both | 6.7 |
| dtln-both | 6.3 |
| vad-orig | 12.8 |
| vad-rnnoise | 12.7 |
| vad-deepfilternet | 9.8 |
| vad-gtcrn | 11.0 |
| vad-dtln | 12.4 |

### What the detector passed

**Speech passed**: seconds of reference speech inside the detector's clips, of all the reference speech; higher is
better. The reference speech is the 20 ms cells of the `libri_clean` copy of each file louder than its quiet floor
(10th percentile) + 12 dB; LibriSpeech sets only (the others have no clean copy). Identical for `-cfar-only` and
`-both`: the CFAR hears the same audio in both.

| run | libri_clean | libri_babble_10 | libri_babble_0 | libri_cafe_10 | libri_cafe_0 |
|---|---|---|---|---|---|
| orig | 93% (673 s) | 36% (258 s) | 1% (6 s) | 54% (389 s) | 2% (11 s) |
| rnnoise-cfar-only | 94% (677 s) | 92% (665 s) | 70% (504 s) | 95% (690 s) | 96% (693 s) |
| deepfilternet-cfar-only | 93% (676 s) | 95% (690 s) | 86% (622 s) | 96% (693 s) | 95% (690 s) |
| gtcrn-cfar-only | 94% (682 s) | 89% (640 s) | 50% (362 s) | 95% (689 s) | 78% (564 s) |
| dtln-cfar-only | 93% (676 s) | 93% (671 s) | 72% (524 s) | 95% (685 s) | 94% (678 s) |
| rnnoise-both | 94% (677 s) | 92% (665 s) | 70% (504 s) | 95% (690 s) | 96% (693 s) |
| deepfilternet-both | 93% (676 s) | 95% (690 s) | 86% (622 s) | 96% (693 s) | 95% (690 s) |
| gtcrn-both | 94% (682 s) | 89% (640 s) | 50% (362 s) | 95% (689 s) | 78% (564 s) |
| dtln-both | 93% (676 s) | 93% (671 s) | 72% (524 s) | 95% (685 s) | 94% (678 s) |

**False alarms**: seconds of clips with no reference speech in them; lower is better.

| run | libri_clean | libri_babble_10 | libri_babble_0 | libri_cafe_10 | libri_cafe_0 |
|---|---|---|---|---|---|
| orig | 0.0 | 4.4 | 4.4 | 0.0 | 0.0 |
| rnnoise-cfar-only | 0.0 | 3.9 | 7.5 | 0.0 | 0.0 |
| deepfilternet-cfar-only | 0.0 | 3.6 | 10.1 | 0.0 | 1.6 |
| gtcrn-cfar-only | 0.0 | 9.8 | 6.4 | 0.0 | 3.6 |
| dtln-cfar-only | 0.0 | 9.9 | 5.3 | 0.0 | 4.8 |
| rnnoise-both | 0.0 | 3.9 | 7.5 | 0.0 | 0.0 |
| deepfilternet-both | 0.0 | 3.6 | 10.1 | 0.0 | 1.6 |
| gtcrn-both | 0.0 | 9.8 | 6.4 | 0.0 | 3.6 |
| dtln-both | 0.0 | 9.9 | 5.3 | 0.0 | 4.8 |

### Denoiser speed

`denoise.py` over every set, one CPU thread (WSL, Python). Real-time factor = processing time / audio time; lower is
faster. GTCRN and DTLN run frame by frame from Python, so theirs includes Python's overhead per frame; RNNoise and
DeepFilterNet include the 16 <-> 48 kHz resampling and starting their program per file. The delay each adds when
live, by design: RNNoise 10 ms (one frame), GTCRN 32 ms (its 512-sample window), DTLN 32 ms, DeepFilterNet about
40 ms (published figures; not measured here).

| denoiser | audio s | work s | real-time factor |
|---|---|---|---|
| rnnoise | 7089 | 62 | 0.0088 |
| deepfilternet | 7089 | 486 | 0.0686 |
| gtcrn | 7089 | 205 | 0.0289 |
| dtln | 7089 | 124 | 0.0175 |

### Clips of at least 3 s

`listening.min_clip_ms=3000`: a clip shorter than 3 s gets the audio before it added to its start (no waiting). Same
model and sets; `orig-rebased` is `orig` again after rebasing on dev (identical numbers).

| run | libri_clean | libri_babble_10 | libri_babble_0 | libri_cafe_10 | libri_cafe_0 | ami_close | ami_far | tts_baseline |
|---|---|---|---|---|---|---|---|---|
| orig-rebased | 12.3 (103/115/82) | 66.5 (142/1455/19) | 99.3 (29/2385/0) | 47.5 (156/972/26) | 98.4 (9/2381/0) | 57.2 (136/1289/18) | 86.9 (107/2082/3) | 5.8 (3/4/0) |
| orig-min3s | 12.5 (85/110/109) | 62.1 (162/1314/32) | 99.4 (26/2389/0) | 44.1 (172/830/69) | 98.1 (8/2375/0) | 52.2 (159/1131/25) | 82.0 (83/1982/2) | 8.3 (3/4/3) |
| rnnoise-cfar-only | 11.4 (97/107/74) | 23.3 (224/207/134) | 76.5 (560/1260/38) | 11.4 (123/79/76) | 26.9 (393/153/107) | 55.1 (121/1254/14) | 85.0 (93/2046/3) | 5.8 (3/4/0) |
| rnnoise-cfar-only-min3s | 12.2 (83/101/113) | 23.5 (183/190/199) | 75.8 (624/1161/56) | 11.0 (106/69/92) | 27.4 (380/110/175) | 51.4 (126/1136/34) | 78.6 (102/1876/4) | 8.3 (3/4/3) |
| deepfilternet-cfar-only | 11.9 (101/107/82) | 17.7 (189/112/128) | 72.6 (780/925/60) | 10.4 (123/70/60) | 26.4 (377/158/106) | 54.1 (132/1221/11) | 90.0 (64/2201/3) | 5.8 (3/4/0) |
| deepfilternet-cfar-only-min3s | 12.1 (82/105/108) | 18.2 (184/84/175) | 71.7 (744/942/56) | 11.0 (115/58/95) | 28.1 (379/125/178) | 50.9 (163/1097/24) | 87.5 (67/2137/2) | 8.3 (3/4/3) |

BLEU, FLEURS Afrikaans -> English; higher is better.

| run | fleurs_af |
|---|---|
| orig-rebased | 6.4 |
| orig-min3s | 6.8 |
| rnnoise-cfar-only | 6.5 |
| rnnoise-cfar-only-min3s | 6.8 |
| deepfilternet-cfar-only | 6.2 |
| deepfilternet-cfar-only-min3s | 6.5 |

The delay from the end of speech to its text stays about the same (median 770 -> 780 ms on libri_clean, cafe_10 and
ami_far), since nothing waits; the jank metric's word lag grows by 100-450 ms because it spreads a clip's words evenly
over the clip, and the clips are longer.

### Findings

- **Denoise for the detector only.** Every network makes the CFAR pass far more speech in noise (café 0 dB: 2% ->
  78-96%), and WER falls with it (café 10 dB: 47.5 -> 10.4-11.8%; babble 10 dB: 66.5 -> 17.7-24.5%). Giving Whisper
  the denoised audio as well is worse for every network: Whisper copes with noise better than with a denoiser's
  artifacts.
- **Clean speech doesn't get worse**: libri_clean 12.3 -> 10.6-12.2%, tts_baseline unchanged (except DTLN-both).
- **RNNoise or DeepFilterNet.** DeepFilterNet passes the most speech at babble 0 dB (86%) and has the best babble
  WER; RNNoise is close elsewhere at an eighth of the cost, is plain C (no runtime) and adds 10 ms. GTCRN falls
  behind at 0 dB. They do little for the far microphone (ami_far: 86.9 -> 81.8-90.0%), where the problem isn't noise.
- **The clip cutting costs a lot.** Whisper's own VAD on whole files gets 2.5% on libri_clean, 3.0% on café 10 dB and
  34.6% on ami_far, against 12.3 / 47.5 / 86.9% with clips: Whisper loses words at clip edges and without context.
  Denoising doesn't help it (Silero already finds the speech in the noise). Rolling windows (design.md, Streaming)
  are the live way to get some of that context back.
- **3 s clips**: AMI gets better (close 57.2 -> 52.2%, far 86.9 -> 82.0%; with RNNoise for the detector 55.1 -> 51.4%
  and 85.0 -> 78.6%) and FLEURS slightly (6.4 -> 6.8 BLEU), but insertions go up everywhere (the added audio repeats
  words the glue doesn't always find), so LibriSpeech and tts_baseline don't gain. Worth it with a better glue.
