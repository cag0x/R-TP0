#!/usr/bin/env bash
# Downloads the baseline test's source data into build/tmp/baseline/download and unpacks it into .../data.
# Every file is checked against its pinned SHA-256. A file without one yet is checked against the MD5 its source
# publishes, and its SHA-256 is printed to pin here. All data is CC-BY-4.0 (see the README).
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
dl="$root/build/tmp/baseline/download" data="$root/build/tmp/baseline/data"
mkdir -p "$dl" "$data"

ami=https://groups.inf.ed.ac.uk/ami
hf=https://huggingface.co/datasets/google/fleurs/resolve/main/data
# file | url | published md5 (or -) | pinned sha256 (or -)
files=(
    "librispeech-test-clean.tar.gz|https://www.openslr.org/resources/12/test-clean.tar.gz|32fa31d27d2e1cad72775fee3f4849a9|39fde525e59672dc6d1551919b1478f724438a95aa55f874b576be21967e6c23"
    "PCAFETER_16k.zip|https://zenodo.org/records/1227121/files/PCAFETER_16k.zip|99927d148128254141a9417d051510bb|89be7194b83cd583c4b12f4bf7c19e9cf0e612b95312e9f4aedc968cd811bcd5"
    "ami_public_manual_1.6.2.zip|$ami/AMICorpusAnnotations/ami_public_manual_1.6.2.zip|-|b56e5babb2496b8795deeeda7e71178d7fbc9963f94276cf2a3f4b56ebbc9f9d"
    "ES2004a.Mix-Headset.wav|$ami/AMICorpusMirror/amicorpus/ES2004a/audio/ES2004a.Mix-Headset.wav|-|3e2560b19bee6952c7c7ce041b0f1ea8a7ea9468044c4eea79d2a2c67e24ab0f"
    "ES2004a.Array1-01.wav|$ami/AMICorpusMirror/amicorpus/ES2004a/audio/ES2004a.Array1-01.wav|-|6936edac5d0904fc5c4ab175546c5cc5366601fdc1b1e5183a6ea2c10f05d150"
    "EN2002a.Mix-Headset.wav|$ami/AMICorpusMirror/amicorpus/EN2002a/audio/EN2002a.Mix-Headset.wav|-|a15017d0d3c871866971ee178052a0ce3a7e44d6fbf89fc23dcab326511b65f5"
    "EN2002a.Array1-01.wav|$ami/AMICorpusMirror/amicorpus/EN2002a/audio/EN2002a.Array1-01.wav|-|6c0644431679e59adc70129f2ba6c2fb737fa731cf1ffe8a033cd7f0c441170e"
    "fleurs-af_za-test.tar.gz|$hf/af_za/audio/test.tar.gz|-|c76ea67a8adfd83ac14e620327a3d5da83cdbad6b8f95a9c53c867c71411c0b2"
    "fleurs-af_za-test.tsv|$hf/af_za/test.tsv|-|4cc1e5f9f50a7829211d5f052d14f12414fa24ca8b6b4d462323fecfb26129f0"
    "fleurs-en_us-train.tsv|$hf/en_us/train.tsv|-|3ccfc83672cc03a835143e325abb38b4163e3a21725bc1a7d1165bc309b95852"
    "fleurs-en_us-dev.tsv|$hf/en_us/dev.tsv|-|9d57ee7e91e9d4c92edb39f6bbea668ef8dc2a3ff96eb510d5580b2ad05d17ec"
    "fleurs-en_us-test.tsv|$hf/en_us/test.tsv|-|74c046239374deeb60fa63f258f907388093a32bcaa3140965f70ef05c79f7ca"
)

unpinned=0
for entry in "${files[@]}"; do
    IFS='|' read -r name url md5 sha <<<"$entry"
    if [[ ! -f "$dl/$name" ]]; then
        echo "fetching $name"
        # The sources sometimes answer 503 for a moment (AMI's server especially): curl tries again.
        curl -sSL --fail --retry 5 --retry-all-errors --retry-delay 10 -o "$dl/$name.part" "$url"
        mv "$dl/$name.part" "$dl/$name"
    fi
    if [[ $sha != - ]]; then
        echo "$sha  $dl/$name" | sha256sum -c --quiet || { echo "$name: SHA-256 mismatch" >&2; exit 1; }
    else
        if [[ $md5 != - ]]; then
            echo "$md5  $dl/$name" | md5sum -c --quiet || { echo "$name: MD5 mismatch" >&2; exit 1; }
        fi
        echo "pin: $name $(sha256sum "$dl/$name" | cut -d' ' -f1)"
        unpinned=1
    fi
done

unpack() {  # unpack <archive> <marker dir under data>
    [[ -d "$data/$2" ]] && return
    echo "unpacking $1"
    case "$1" in
        *.zip) python3 -I -m zipfile -e "$dl/$1" "$data/" ;;
        *) tar -xzf "$dl/$1" -C "$data/" ;;
    esac
}
unpack librispeech-test-clean.tar.gz LibriSpeech
unpack PCAFETER_16k.zip PCAFETER
mkdir -p "$data/ami"; [[ -d "$data/ami/words" ]] || python3 -I -m zipfile -e "$dl/ami_public_manual_1.6.2.zip" "$data/ami/"
mkdir -p "$data/fleurs-af"; [[ -d "$data/fleurs-af/test" ]] || tar -xzf "$dl/fleurs-af_za-test.tar.gz" -C "$data/fleurs-af/"
echo "data in $data"
((unpinned)) && echo "some files have no pinned SHA-256 yet: add the pin: lines above to this script" >&2
exit 0
