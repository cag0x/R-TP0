#!/usr/bin/env bash
# Fetches the noise-reduction networks tried in issue #51 into build/tmp/baseline/denoise/tools (none is shipped):
#   RNNoise 0.2 (BSD-3-Clause; built here with its model), DeepFilterNet 0.5.6's deep-filter (MIT/Apache-2.0; release
#   binary), GTCRN's streaming ONNX model (MIT), DTLN's two ONNX models (MIT); and whisper.cpp's Silero VAD model
#   (MIT), for whisper-engine.vad_model. Then, once: python3 -m venv build/tmp/baseline/denoise/venv and
#   build/tmp/baseline/denoise/venv/bin/pip install -r tools/baseline/denoise/requirements.txt.
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"
dir="$root/build/tmp/baseline/denoise/tools"
mkdir -p "$dir" && cd "$dir"
get() { [[ -s $2 ]] || curl -fsSL -o "$2" "$1"; }
if [[ ! -x rnnoise/examples/rnnoise_demo ]]; then
    get https://github.com/xiph/rnnoise/releases/download/v0.2/rnnoise-0.2.tar.gz rnnoise.tar.gz
    rm -rf rnnoise && mkdir rnnoise && tar xzf rnnoise.tar.gz -C rnnoise --strip-components=1
    (cd rnnoise && ./configure --quiet --disable-shared && make --quiet -j"$(nproc)")
fi
get https://github.com/Rikorose/DeepFilterNet/releases/download/v0.5.6/deep-filter-0.5.6-x86_64-unknown-linux-musl deep-filter
chmod +x deep-filter
get https://raw.githubusercontent.com/Xiaobin-Rong/gtcrn/main/stream/onnx_models/gtcrn_simple.onnx gtcrn_simple.onnx
get https://raw.githubusercontent.com/breizhn/DTLN/master/pretrained_model/model_1.onnx dtln_1.onnx
get https://raw.githubusercontent.com/breizhn/DTLN/master/pretrained_model/model_2.onnx dtln_2.onnx
get https://huggingface.co/ggml-org/whisper-vad/resolve/main/ggml-silero-v5.1.2.bin ggml-silero-v5.1.2.bin
echo "denoisers in $dir"
