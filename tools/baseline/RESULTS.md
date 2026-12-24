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

**[a, b]** after a number (from issue #56 on) is its 95% confidence interval: the set's utterances resampled with
replacement 1000 times (`stats.py`, fixed seed), the number recomputed each time, the middle 95% kept. It says how far
the number could move on other utterances like these; with 10 files it is wide. Two runs are compared with
`score.py --compare <A> <B>`: B minus A on the same utterances, with a paired interval (the same resamples for both)
and how often B was lower; a change is real when its interval leaves out 0.
Tables marked **test part** ran only the held-out 30% of each set (`PART=test run.sh`, `split.py`); tuning never
looks at those files.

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
- `vad-<orig|net>`: no CFAR. Each whole file goes to Whisper in one call, with **no speech detection at all**. These
  runs set whisper.cpp's Silero VAD, but the engine's call never used it (#186, and the setting is gone since). So
  Whisper heard everything, silence included. They can't be repeated: with the setting gone, `--detector none` keeps
  only the last 30 s of each file. **Not a live result**: Whisper hears minutes of audio at once, with all
  its context, and its text would appear only at the end. It shows what the clip cutting costs, not a live option.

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

### All metrics, per set

Per set, each run: WER % (lower is better) and its substituted / deleted / inserted words, of the reference's; BLEU and chrF (FLEURS, higher is better); speech passed = reference speech inside the detector's clips and false = seconds of clips with no speech (LibriSpeech only); delay = end of speech to its text, median / 90th percentile ms; RTF = Whisper's time / audio time; changes/min = shown words later replaced, per minute; lag = a word's spoken end to its final text, median / 90th percentile ms. Whole-file VAD runs have no delay or lag (their text comes at the end of the file).

**libri_clean**, 2430 reference words

| run | WER % | sub | del | ins | passed | false s | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|---|---|
| orig | 12.3 | 103 | 115 | 82 | 93% (673 of 723 s) | 0.0 | 769 / 795 | 0.021 | 0.0 | 1916 / 3958 |
| rnnoise-cfar-only | 11.4 | 97 | 107 | 74 | 94% (677 of 723 s) | 0.0 | 766 / 791 | 0.019 | 0.0 | 1924 / 3991 |
| deepfilternet-cfar-only | 11.9 | 101 | 107 | 82 | 93% (676 of 723 s) | 0.0 | 771 / 800 | 0.021 | 0.0 | 1941 / 4022 |
| gtcrn-cfar-only | 10.6 | 87 | 103 | 68 | 94% (682 of 723 s) | 0.0 | 778 / 806 | 0.023 | 0.0 | 1978 / 4071 |
| dtln-cfar-only | 12.2 | 102 | 111 | 83 | 93% (676 of 723 s) | 0.0 | 778 / 811 | 0.025 | 0.0 | 1933 / 3980 |
| rnnoise-both | 11.1 | 97 | 102 | 71 | 94% (677 of 723 s) | 0.0 | 765 / 792 | 0.018 | 0.0 | 1927 / 3978 |
| deepfilternet-both | 12.2 | 107 | 97 | 93 | 93% (676 of 723 s) | 0.0 | 770 / 797 | 0.021 | 0.0 | 1959 / 4020 |
| gtcrn-both | 11.9 | 92 | 98 | 99 | 94% (682 of 723 s) | 0.0 | 774 / 805 | 0.024 | 0.0 | 1997 / 4104 |
| dtln-both | 12.0 | 104 | 108 | 79 | 93% (676 of 723 s) | 0.0 | 771 / 799 | 0.021 | 0.0 | 1914 / 3953 |
| vad-orig | 2.5 | 49 | 8 | 4 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-rnnoise | 2.4 | 48 | 7 | 4 | n/a | n/a | n/a | 0.012 | n/a | n/a |
| vad-deepfilternet | 2.6 | 51 | 8 | 4 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-gtcrn | 2.5 | 49 | 9 | 3 | n/a | n/a | n/a | 0.012 | n/a | n/a |
| vad-dtln | 2.4 | 48 | 8 | 3 | n/a | n/a | n/a | 0.012 | n/a | n/a |
| orig-min3s | 12.5 | 85 | 110 | 109 | 96% (691 of 723 s) | 0.0 | 783 / 818 | 0.024 | 0.0 | 2022 / 3974 |
| rnnoise-cfar-only-min3s | 12.2 | 83 | 101 | 113 | 96% (694 of 723 s) | 0.0 | 773 / 798 | 0.020 | 0.0 | 2023 / 3991 |
| deepfilternet-cfar-only-min3s | 12.1 | 82 | 105 | 108 | 96% (693 of 723 s) | 0.0 | 773 / 797 | 0.020 | 0.0 | 2026 / 4008 |

**libri_babble_10**, 2430 reference words

| run | WER % | sub | del | ins | passed | false s | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|---|---|
| orig | 66.5 | 142 | 1455 | 19 | 36% (258 of 723 s) | 4.4 | 772 / 803 | 0.010 | 0.0 | 1537 / 2606 |
| rnnoise-cfar-only | 23.3 | 224 | 207 | 134 | 92% (665 of 723 s) | 3.9 | 769 / 811 | 0.019 | 0.0 | 1953 / 4164 |
| deepfilternet-cfar-only | 17.7 | 189 | 112 | 128 | 95% (690 of 723 s) | 3.6 | 774 / 805 | 0.019 | 0.0 | 2032 / 4219 |
| gtcrn-cfar-only | 24.5 | 221 | 247 | 128 | 89% (640 of 723 s) | 9.8 | 779 / 811 | 0.021 | 0.0 | 1873 / 4008 |
| dtln-cfar-only | 20.6 | 193 | 158 | 150 | 93% (671 of 723 s) | 9.9 | 778 / 811 | 0.021 | 0.0 | 1945 / 4090 |
| rnnoise-both | 31.2 | 364 | 220 | 173 | 92% (665 of 723 s) | 3.9 | 766 / 803 | 0.018 | 0.0 | 1972 / 4202 |
| deepfilternet-both | 25.3 | 283 | 129 | 202 | 95% (690 of 723 s) | 3.6 | 774 / 811 | 0.020 | 0.0 | 2044 / 4234 |
| gtcrn-both | 29.1 | 312 | 261 | 133 | 89% (640 of 723 s) | 9.8 | 780 / 818 | 0.024 | 0.0 | 1875 / 4007 |
| dtln-both | 24.6 | 287 | 152 | 158 | 93% (671 of 723 s) | 9.9 | 778 / 817 | 0.025 | 0.0 | 1969 / 4106 |
| vad-orig | 4.7 | 91 | 13 | 9 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-rnnoise | 9.7 | 171 | 36 | 29 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-deepfilternet | 10.0 | 147 | 75 | 21 | n/a | n/a | n/a | 0.010 | n/a | n/a |
| vad-gtcrn | 7.1 | 128 | 24 | 21 | n/a | n/a | n/a | 0.015 | n/a | n/a |
| vad-dtln | 7.1 | 124 | 15 | 33 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| orig-min3s | 62.1 | 162 | 1314 | 32 | 44% (317 of 723 s) | 4.4 | 775 / 808 | 0.009 | 0.0 | 1828 / 2896 |
| rnnoise-cfar-only-min3s | 23.5 | 183 | 190 | 199 | 94% (680 of 723 s) | 2.7 | 772 / 803 | 0.022 | 0.0 | 2081 / 4140 |
| deepfilternet-cfar-only-min3s | 18.2 | 184 | 84 | 175 | 97% (701 of 723 s) | 0.0 | 773 / 802 | 0.018 | 0.0 | 2120 / 4192 |

**libri_babble_0**, 2430 reference words

| run | WER % | sub | del | ins | passed | false s | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|---|---|
| orig | 99.3 | 29 | 2385 | 0 | 1% (6 of 723 s) | 4.4 | 812 / 875 | 0.001 | 0.0 | 1271 / 2008 |
| rnnoise-cfar-only | 76.5 | 560 | 1260 | 38 | 70% (504 of 723 s) | 7.5 | 790 / 854 | 0.024 | 0.0 | 1924 / 3921 |
| deepfilternet-cfar-only | 72.6 | 780 | 925 | 60 | 86% (622 of 723 s) | 10.1 | 797 / 875 | 0.032 | 0.0 | 1909 / 4068 |
| gtcrn-cfar-only | 80.5 | 529 | 1403 | 23 | 50% (362 of 723 s) | 6.4 | 804 / 881 | 0.029 | 0.0 | 1722 / 3113 |
| dtln-cfar-only | 74.5 | 648 | 1096 | 66 | 72% (524 of 723 s) | 5.3 | 796 / 885 | 0.031 | 0.0 | 1858 / 3903 |
| rnnoise-both | 86.7 | 966 | 1117 | 25 | 70% (504 of 723 s) | 7.5 | 813 / 1133 | 0.037 | 0.0 | 1998 / 3973 |
| deepfilternet-both | 84.2 | 1020 | 966 | 59 | 86% (622 of 723 s) | 10.1 | 805 / 1137 | 0.049 | 0.0 | 1964 / 4052 |
| gtcrn-both | 88.4 | 561 | 1573 | 14 | 50% (362 of 723 s) | 6.4 | 812 / 882 | 0.030 | 0.0 | 1704 / 2931 |
| dtln-both | 84.6 | 839 | 1153 | 64 | 72% (524 of 723 s) | 5.3 | 816 / 911 | 0.038 | 0.0 | 1943 / 4005 |
| vad-orig | 73.2 | 503 | 1091 | 185 | n/a | n/a | n/a | 0.013 | n/a | n/a |
| vad-rnnoise | 93.7 | 751 | 1246 | 279 | n/a | n/a | n/a | 0.026 | n/a | n/a |
| vad-deepfilternet | 98.0 | 967 | 914 | 500 | n/a | n/a | n/a | 0.026 | n/a | n/a |
| vad-gtcrn | 104.3 | 741 | 1371 | 423 | n/a | n/a | n/a | 0.033 | n/a | n/a |
| vad-dtln | 90.5 | 1438 | 267 | 494 | n/a | n/a | n/a | 0.029 | n/a | n/a |
| orig-min3s | 99.4 | 26 | 2389 | 0 | 1% (8 of 723 s) | 4.4 | 808 / 848 | 0.001 | 0.0 | 1276 / 2065 |
| rnnoise-cfar-only-min3s | 75.8 | 624 | 1161 | 56 | 74% (537 of 723 s) | 4.1 | 800 / 874 | 0.026 | 0.0 | 2115 / 3833 |
| deepfilternet-cfar-only-min3s | 71.7 | 744 | 942 | 56 | 90% (649 of 723 s) | 4.2 | 782 / 847 | 0.027 | 0.0 | 2141 / 4072 |

**libri_cafe_10**, 2430 reference words

| run | WER % | sub | del | ins | passed | false s | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|---|---|
| orig | 47.5 | 156 | 972 | 26 | 54% (389 of 723 s) | 0.0 | 763 / 796 | 0.011 | 0.0 | 1570 / 2827 |
| rnnoise-cfar-only | 11.4 | 123 | 79 | 76 | 95% (690 of 723 s) | 0.0 | 767 / 795 | 0.016 | 0.0 | 1980 / 4085 |
| deepfilternet-cfar-only | 10.4 | 123 | 70 | 60 | 96% (693 of 723 s) | 0.0 | 770 / 801 | 0.018 | 0.0 | 2091 / 4213 |
| gtcrn-cfar-only | 10.9 | 114 | 77 | 75 | 95% (689 of 723 s) | 0.0 | 774 / 804 | 0.018 | 0.0 | 1999 / 4159 |
| dtln-cfar-only | 11.8 | 127 | 88 | 72 | 95% (685 of 723 s) | 0.0 | 775 / 805 | 0.019 | 0.0 | 1978 / 4095 |
| rnnoise-both | 15.9 | 197 | 92 | 98 | 95% (690 of 723 s) | 0.0 | 771 / 802 | 0.017 | 0.0 | 1984 / 4072 |
| deepfilternet-both | 12.4 | 138 | 80 | 84 | 96% (693 of 723 s) | 0.0 | 772 / 807 | 0.020 | 0.0 | 2085 / 4240 |
| gtcrn-both | 13.5 | 159 | 79 | 89 | 95% (689 of 723 s) | 0.0 | 777 / 810 | 0.022 | 0.0 | 2021 / 4155 |
| dtln-both | 13.0 | 152 | 89 | 75 | 95% (685 of 723 s) | 0.0 | 770 / 798 | 0.017 | 0.0 | 1964 / 4073 |
| vad-orig | 3.0 | 54 | 11 | 8 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-rnnoise | 4.2 | 83 | 14 | 4 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-deepfilternet | 3.7 | 70 | 17 | 3 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-gtcrn | 3.9 | 71 | 15 | 9 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-dtln | 4.0 | 73 | 16 | 7 | n/a | n/a | n/a | 0.012 | n/a | n/a |
| orig-min3s | 44.1 | 172 | 830 | 69 | 62% (447 of 723 s) | 0.0 | 772 / 799 | 0.013 | 0.0 | 1839 / 2980 |
| rnnoise-cfar-only-min3s | 11.0 | 106 | 69 | 92 | 97% (702 of 723 s) | 0.0 | 774 / 800 | 0.017 | 0.0 | 2041 / 4071 |
| deepfilternet-cfar-only-min3s | 11.0 | 115 | 58 | 95 | 97% (702 of 723 s) | 0.0 | 770 / 798 | 0.016 | 0.0 | 2159 / 4187 |

**libri_cafe_0**, 2430 reference words

| run | WER % | sub | del | ins | passed | false s | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|---|---|
| orig | 98.4 | 9 | 2381 | 0 | 2% (11 of 723 s) | 0.0 | 772 / 782 | 0.000 | 0.0 | 1420 / 2254 |
| rnnoise-cfar-only | 26.9 | 393 | 153 | 107 | 96% (693 of 723 s) | 0.0 | 767 / 800 | 0.017 | 0.0 | 2101 / 4383 |
| deepfilternet-cfar-only | 26.4 | 377 | 158 | 106 | 95% (690 of 723 s) | 1.6 | 773 / 809 | 0.019 | 0.0 | 2089 / 4425 |
| gtcrn-cfar-only | 42.5 | 427 | 513 | 92 | 78% (564 of 723 s) | 3.6 | 777 / 824 | 0.021 | 0.0 | 1709 / 3478 |
| dtln-cfar-only | 30.1 | 388 | 211 | 132 | 94% (678 of 723 s) | 4.8 | 779 / 819 | 0.021 | 0.0 | 2103 / 4248 |
| rnnoise-both | 42.7 | 683 | 227 | 128 | 96% (693 of 723 s) | 0.0 | 770 / 815 | 0.018 | 0.0 | 2096 / 4375 |
| deepfilternet-both | 33.1 | 502 | 199 | 104 | 95% (690 of 723 s) | 1.6 | 776 / 826 | 0.021 | 0.0 | 2097 / 4383 |
| gtcrn-both | 51.3 | 547 | 598 | 102 | 78% (564 of 723 s) | 3.6 | 784 / 848 | 0.024 | 0.0 | 1697 / 3443 |
| dtln-both | 43.7 | 550 | 383 | 129 | 94% (678 of 723 s) | 4.8 | 784 / 849 | 0.027 | 0.0 | 2098 / 4235 |
| vad-orig | 12.1 | 209 | 44 | 41 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-rnnoise | 29.5 | 510 | 135 | 73 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-deepfilternet | 20.3 | 324 | 128 | 41 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| vad-gtcrn | 21.2 | 337 | 122 | 56 | n/a | n/a | n/a | 0.015 | n/a | n/a |
| vad-dtln | 22.2 | 403 | 82 | 54 | n/a | n/a | n/a | 0.011 | n/a | n/a |
| orig-min3s | 98.1 | 8 | 2375 | 0 | 2% (15 of 723 s) | 0.0 | 773 / 825 | 0.000 | 0.0 | 1851 / 2861 |
| rnnoise-cfar-only-min3s | 27.4 | 380 | 110 | 175 | 97% (704 of 723 s) | 0.0 | 769 / 805 | 0.018 | 0.0 | 2176 / 4332 |
| deepfilternet-cfar-only-min3s | 28.1 | 379 | 125 | 178 | 97% (700 of 723 s) | 0.0 | 769 / 801 | 0.018 | 0.0 | 2187 / 4359 |

**ami_close**, 2521 reference words

| run | WER % | sub | del | ins | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|
| orig | 57.2 | 136 | 1289 | 18 | 770 / 805 | 0.015 | 0.0 | 1673 / 3361 |
| rnnoise-cfar-only | 55.1 | 121 | 1254 | 14 | 768 / 804 | 0.014 | 0.0 | 1761 / 3629 |
| deepfilternet-cfar-only | 54.1 | 132 | 1221 | 11 | 772 / 807 | 0.015 | 0.0 | 1818 / 3689 |
| gtcrn-cfar-only | 53.9 | 151 | 1197 | 10 | 774 / 808 | 0.017 | 0.0 | 1801 / 3715 |
| dtln-cfar-only | 53.7 | 137 | 1198 | 20 | 778 / 816 | 0.018 | 0.0 | 1773 / 3746 |
| rnnoise-both | 56.7 | 138 | 1279 | 12 | 767 / 798 | 0.013 | 0.0 | 1738 / 3626 |
| deepfilternet-both | 56.0 | 168 | 1227 | 17 | 776 / 813 | 0.015 | 0.0 | 1827 / 3716 |
| gtcrn-both | 55.6 | 160 | 1229 | 13 | 776 / 814 | 0.018 | 0.0 | 1791 / 3756 |
| dtln-both | 54.0 | 191 | 1151 | 20 | 778 / 824 | 0.021 | 0.0 | 1810 / 3889 |
| vad-orig | 26.0 | 148 | 475 | 32 | n/a | 0.014 | n/a | n/a |
| vad-rnnoise | 26.5 | 152 | 491 | 26 | n/a | 0.013 | n/a | n/a |
| vad-deepfilternet | 30.8 | 167 | 587 | 22 | n/a | 0.013 | n/a | n/a |
| vad-gtcrn | 28.2 | 147 | 536 | 27 | n/a | 0.015 | n/a | n/a |
| vad-dtln | 29.0 | 135 | 580 | 16 | n/a | 0.013 | n/a | n/a |
| orig-min3s | 52.2 | 159 | 1131 | 25 | 779 / 810 | 0.020 | 0.0 | 1980 / 3243 |
| rnnoise-cfar-only-min3s | 51.4 | 126 | 1136 | 34 | 775 / 815 | 0.017 | 0.0 | 2025 / 3531 |
| deepfilternet-cfar-only-min3s | 50.9 | 163 | 1097 | 24 | 775 / 809 | 0.017 | 0.0 | 2032 / 3624 |

**ami_far**, 2521 reference words

| run | WER % | sub | del | ins | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|
| orig | 86.9 | 107 | 2082 | 3 | 765 / 831 | 0.006 | 0.0 | 1436 / 2192 |
| rnnoise-cfar-only | 85.0 | 93 | 2046 | 3 | 768 / 801 | 0.006 | 0.0 | 1445 / 2228 |
| deepfilternet-cfar-only | 90.0 | 64 | 2201 | 3 | 782 / 820 | 0.003 | 0.0 | 1641 / 2778 |
| gtcrn-cfar-only | 81.8 | 104 | 1956 | 3 | 780 / 839 | 0.009 | 0.0 | 1552 / 2553 |
| dtln-cfar-only | 84.4 | 76 | 2048 | 3 | 774 / 805 | 0.005 | 0.0 | 1503 / 2405 |
| rnnoise-both | 86.4 | 91 | 2084 | 3 | 768 / 836 | 0.008 | 0.0 | 1443 / 2244 |
| deepfilternet-both | 91.5 | 73 | 2230 | 3 | 778 / 850 | 0.004 | 0.0 | 1641 / 2849 |
| gtcrn-both | 82.5 | 121 | 1957 | 2 | 778 / 840 | 0.009 | 0.0 | 1570 / 2697 |
| dtln-both | 87.7 | 90 | 2118 | 3 | 780 / 829 | 0.008 | 0.0 | 1525 / 2522 |
| vad-orig | 34.6 | 208 | 629 | 36 | n/a | 0.014 | n/a | n/a |
| vad-rnnoise | 42.7 | 385 | 670 | 22 | n/a | 0.013 | n/a | n/a |
| vad-deepfilternet | 60.1 | 166 | 1340 | 10 | n/a | 0.009 | n/a | n/a |
| vad-gtcrn | 37.6 | 255 | 658 | 36 | n/a | 0.013 | n/a | n/a |
| vad-dtln | 60.3 | 695 | 804 | 22 | n/a | 0.014 | n/a | n/a |
| orig-min3s | 82.0 | 83 | 1982 | 2 | 781 / 837 | 0.006 | 0.0 | 1875 / 2920 |
| rnnoise-cfar-only-min3s | 78.6 | 102 | 1876 | 4 | 778 / 827 | 0.006 | 0.0 | 1894 / 2917 |
| deepfilternet-cfar-only-min3s | 87.5 | 67 | 2137 | 2 | 785 / 810 | 0.004 | 0.0 | 1960 / 2996 |

**tts_baseline**, 120 reference words

| run | WER % | sub | del | ins | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|---|---|
| orig | 5.8 | 3 | 4 | 0 | 757 / 777 | 0.013 | 0.0 | 1538 / 2631 |
| rnnoise-cfar-only | 5.8 | 3 | 4 | 0 | 755 / 775 | 0.013 | 0.0 | 1537 / 2630 |
| deepfilternet-cfar-only | 5.8 | 3 | 4 | 0 | 758 / 776 | 0.013 | 0.0 | 1538 / 2631 |
| gtcrn-cfar-only | 5.8 | 3 | 4 | 0 | 757 / 776 | 0.014 | 0.0 | 1542 / 2633 |
| dtln-cfar-only | 5.8 | 3 | 4 | 0 | 757 / 775 | 0.013 | 0.0 | 1540 / 2632 |
| rnnoise-both | 5.8 | 4 | 3 | 0 | 755 / 774 | 0.013 | 0.0 | 1537 / 2629 |
| deepfilternet-both | 5.8 | 3 | 4 | 0 | 758 / 778 | 0.013 | 0.0 | 1538 / 2633 |
| gtcrn-both | 5.8 | 3 | 4 | 0 | 753 / 774 | 0.013 | 0.0 | 1540 / 2631 |
| dtln-both | 8.3 | 4 | 6 | 0 | 756 / 774 | 0.013 | 0.0 | 1539 / 2634 |
| vad-orig | 2.5 | 3 | 0 | 0 | n/a | 0.008 | n/a | n/a |
| vad-rnnoise | 2.5 | 3 | 0 | 0 | n/a | 0.008 | n/a | n/a |
| vad-deepfilternet | 2.5 | 3 | 0 | 0 | n/a | 0.008 | n/a | n/a |
| vad-gtcrn | 2.5 | 3 | 0 | 0 | n/a | 0.008 | n/a | n/a |
| vad-dtln | 2.5 | 3 | 0 | 0 | n/a | 0.009 | n/a | n/a |
| orig-min3s | 8.3 | 3 | 4 | 3 | 763 / 783 | 0.016 | 0.0 | 1592 / 2777 |
| rnnoise-cfar-only-min3s | 8.3 | 3 | 4 | 3 | 760 / 782 | 0.016 | 0.0 | 1591 / 2776 |
| deepfilternet-cfar-only-min3s | 8.3 | 3 | 4 | 3 | 762 / 782 | 0.016 | 0.0 | 1592 / 2778 |

**fleurs_af**

| run | BLEU | chrF | delay p50/p90 | RTF | changes/min | lag p50/p90 |
|---|---|---|---|---|---|---|
| orig | 6.4 | 25.1 | 815 / 883 | 0.022 | 0.0 | 2073 / 4255 |
| rnnoise-cfar-only | 6.5 | 25.0 | 807 / 870 | 0.020 | 0.0 | 2122 / 4297 |
| deepfilternet-cfar-only | 6.2 | 24.4 | 809 / 886 | 0.020 | 0.0 | 2142 / 4336 |
| gtcrn-cfar-only | 6.5 | 25.3 | 814 / 896 | 0.023 | 0.0 | 2158 / 4352 |
| dtln-cfar-only | 6.5 | 25.0 | 815 / 892 | 0.022 | 0.0 | 2127 / 4333 |
| rnnoise-both | 6.1 | 25.0 | 807 / 871 | 0.020 | 0.0 | 2143 / 4314 |
| deepfilternet-both | 6.0 | 24.3 | 816 / 881 | 0.019 | 0.0 | 2172 / 4428 |
| gtcrn-both | 6.7 | 25.4 | 824 / 900 | 0.024 | 0.0 | 2165 / 4481 |
| dtln-both | 6.3 | 25.0 | 825 / 909 | 0.024 | 0.0 | 2186 / 4357 |
| vad-orig | 12.8 | 42.5 | n/a | 0.018 | n/a | n/a |
| vad-rnnoise | 12.7 | 42.0 | n/a | 0.017 | n/a | n/a |
| vad-deepfilternet | 9.8 | 30.9 | n/a | 0.009 | n/a | n/a |
| vad-gtcrn | 11.0 | 40.0 | n/a | 0.022 | n/a | n/a |
| vad-dtln | 12.4 | 40.6 | n/a | 0.020 | n/a | n/a |
| orig-min3s | 6.8 | 26.3 | 837 / 895 | 0.026 | 0.0 | 2243 / 4088 |
| rnnoise-cfar-only-min3s | 6.8 | 25.7 | 833 / 889 | 0.024 | 0.0 | 2280 / 4172 |
| deepfilternet-cfar-only-min3s | 6.5 | 24.8 | 825 / 879 | 0.020 | 0.0 | 2280 / 4211 |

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
