#!/bin/bash
# Unpacks the engine layer of Epic's official image ghcr.io/epicgames/unreal-engine (dev-slim-4.27.2) straight to disk.
# Needs GH_TOKEN with read:packages of an account linked to Epic Games. Usage: fetch_engine.sh TARGET_DIR [tar options]
set -euo pipefail
DEST="$1"; shift
USER_NAME="${GITHUB_REPOSITORY_OWNER:?}"
IMG=epicgames/unreal-engine; TAG=dev-slim-4.27.2
T=$(curl -fsS -u "$USER_NAME:$GH_TOKEN" "https://ghcr.io/token?service=ghcr.io&scope=repository:$IMG:pull" | jq -r .token)
echo "::add-mask::$T"
curl -fsS -H "Authorization: Bearer $T" -H 'Accept: application/vnd.docker.distribution.manifest.v2+json' -H 'Accept: application/vnd.oci.image.manifest.v1+json' "https://ghcr.io/v2/$IMG/manifests/$TAG" > /tmp/manifest.json
sudo mkdir -p "$DEST"; sudo chown "$(id -u):$(id -g)" "$DEST"
# the two largest layers are the engine itself and its derived data cache
n=0
jq -r '.layers | sort_by(-.size) | .[0:2][] | [.digest,.size] | @tsv' /tmp/manifest.json | while read -r digest size; do
  n=$((n+1))
  [ "$n" = 2 ] && [ "${WITH_DDC:-1}" = 0 ] && continue
  echo "layer $n: $((size/1000000)) MB"
  curl -fsSL --retry 3 -H "Authorization: Bearer $T" "https://ghcr.io/v2/$IMG/blobs/$digest" | pigz -dc | tar -x -C "$DEST" --strip-components=3 --no-same-owner "$@"
done
