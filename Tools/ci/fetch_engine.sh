#!/bin/bash
# Unpacks the engine layer of Epic's official image ghcr.io/epicgames/unreal-engine (dev-slim-4.27.2) straight to disk.
# Needs GH_TOKEN with read:packages of an account linked to Epic Games. Usage: fetch_engine.sh TARGET_DIR [tar options]
set -euo pipefail
DEST="$1"; shift
HERE="$(cd "$(dirname "$0")" && pwd)"
IMG=epicgames/unreal-engine; TAG=dev-slim-4.27.2
REG_TOKEN=$(curl -fsS -u "${GITHUB_REPOSITORY_OWNER:?}:$GH_TOKEN" "https://ghcr.io/token?service=ghcr.io&scope=repository:$IMG:pull" | jq -r .token)
echo "::add-mask::$REG_TOKEN"; export REG_TOKEN
curl -fsS -H "Authorization: Bearer $REG_TOKEN" -H 'Accept: application/vnd.docker.distribution.manifest.v2+json' -H 'Accept: application/vnd.oci.image.manifest.v1+json' "https://ghcr.io/v2/$IMG/manifests/$TAG" > /tmp/manifest.json
sudo mkdir -p "$DEST"; sudo chown "$(id -u):$(id -g)" "$DEST"
read -r digest size < <(jq -r '.layers | sort_by(-.size) | .[0] | [.digest,.size] | @tsv' /tmp/manifest.json)
echo "engine layer: $((size/1000000)) MB"
python3 "$HERE/blob.py" "$IMG" "$digest" "$size" | pigz -dc | tar -x -C "$DEST" --strip-components=3 --no-same-owner "$@"
